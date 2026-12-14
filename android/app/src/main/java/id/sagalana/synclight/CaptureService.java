package id.sagalana.synclight;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.Image;
import android.media.ImageReader;
import android.media.projection.MediaProjection;
import android.media.projection.MediaProjectionManager;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.PowerManager;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.nio.ByteBuffer;

/**
 * Layanan SyncLight di Android Box:
 * - Server UDP 4049: ESP32 mengirim "SYNCLIGHT_HELLO", IP-nya didaftarkan
 *   sebagai tujuan, dibalas "SYNCLIGHT_OK <jumlahLED>".
 * - MediaProjection menangkap layar 320x180, warna tepi gambar disampling
 *   per zona LED, lalu dikirim sebagai frame DDP ke ESP32 (UDP 4048).
 */
public class CaptureService extends Service {
    public static final String ACTION_START = "id.sagalana.synclight.START";
    public static final String ACTION_STOP = "id.sagalana.synclight.STOP";
    public static final String EXTRA_RESULT_CODE = "resultCode";
    public static final String EXTRA_RESULT_DATA = "resultData";
    public static final int SERVER_PORT = 4049;

    private int capW = 1920;
    private int capH = 1080;
    private static final long FRAME_MS = 66; // ~15 fps, cukup untuk ambient

    public static StatusListener listener;
    public static volatile boolean running = false;
    public static volatile String espIp = "";
    public static volatile long framesSent = 0;
    public static volatile boolean screenBlack = false;
    public static volatile int lastR, lastG, lastB;
    private long lastReportMs = 0;
    public static UsbLed usbLed;
    public static volatile int testPos = 24;
    public static volatile boolean testMode = true;
    public static volatile int pointX = 500, pointY = 500;
    public static volatile int outputMode = 0;
    /* White balance % (0..200), diatur slider di MainActivity. */
    public static volatile int wbIntR = 100, wbIntG = 100, wbIntB = 100;
    public static volatile int wbStripR = 100, wbStripG = 100, wbStripB = 100;

    public static int wb(int v, int gainPct) {
        int r = v * gainPct / 100;
        return r > 255 ? 255 : r;
    }

    private MediaProjection projection;
    private VirtualDisplay virtualDisplay;
    private ImageReader imageReader;
    private HandlerThread thread;
    private Handler handler;
    private PowerManager.WakeLock wakeLock;
    private final DdpSender sender = new DdpSender();
    private Prefs prefs;
    private long lastFrameMs = 0;
    private volatile boolean serverOn = false;
    private DatagramSocket serverSocket;

    private static void report(String text) {
        StatusListener l = listener;
        if (l != null) l.onStatus(text);
    }

    @Override
    public IBinder onBind(Intent intent) { return null; }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        if (intent != null && ACTION_STOP.equals(intent.getAction())) {
            stopEverything();
            stopSelf();
            return START_NOT_STICKY;
        }
        prefs = Prefs.load(this);
        testPos = prefs.testPos; testMode = prefs.testMode;
        pointX = prefs.pointX; pointY = prefs.pointY;
        outputMode = prefs.outputMode;
        if (usbLed == null) usbLed = new UsbLed(this, listener);
        usbLed.scanAndConnect();
        if (usbLed.connected) usbLed.sendConfig(prefs.total(), 160);
        if (prefs.espIp != null && prefs.espIp.length() > 0) espIp = prefs.espIp;
        startForeground(1, buildNotification());
        startServer();
        running = true;

        if (intent != null && intent.hasExtra(EXTRA_RESULT_CODE)) {
            int code = intent.getIntExtra(EXTRA_RESULT_CODE, 0);
            Intent data = intent.getParcelableExtra(EXTRA_RESULT_DATA);
            startCapture(code, data);
        } else {
            report("Server aktif di port " + SERVER_PORT + ". Menunggu ESP32 / izin tangkap layar.");
        }
        return START_STICKY;
    }

    private Notification buildNotification() {
        String channelId = "synclight";
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationManager nm = (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null && nm.getNotificationChannel(channelId) == null) {
                nm.createNotificationChannel(new NotificationChannel(
                    channelId, "SyncLight", NotificationManager.IMPORTANCE_LOW));
            }
        }
        Intent open = new Intent(this, MainActivity.class);
        PendingIntent pi = PendingIntent.getActivity(this, 0, open, 0);
        Notification.Builder b = Build.VERSION.SDK_INT >= 26
            ? new Notification.Builder(this, channelId)
            : new Notification.Builder(this);
        return b.setContentTitle("SyncLight Box v0.27")
            .setContentText("Mengirim warna layar ke LED strip")
            .setSmallIcon(android.R.drawable.presence_video_online)
            .setContentIntent(pi)
            .build();
    }

    // ---- Server pendaftaran ESP32 (UDP 4049) ----
    private void startServer() {
        if (serverOn) return;
        serverOn = true;
        Thread t = new Thread(new ServerRunnable(this));
        t.setDaemon(true);
        t.start();
    }

    void serverLoop() {
        try {
            serverSocket = new DatagramSocket(SERVER_PORT);
            byte[] buf = new byte[256];
            while (serverOn) {
                DatagramPacket pkt = new DatagramPacket(buf, buf.length);
                serverSocket.receive(pkt);
                String msg = new String(pkt.getData(), 0, pkt.getLength(), "UTF-8").trim();
                if (msg.startsWith("SYNCLIGHT_HELLO")) {
                    espIp = pkt.getAddress().getHostAddress();
                    if (prefs != null) { prefs.espIp = espIp; prefs.save(this); }
                    String reply = "SYNCLIGHT_OK " + (prefs != null ? prefs.total() : 0);
                    byte[] rb = reply.getBytes("UTF-8");
                    serverSocket.send(new DatagramPacket(rb, rb.length, pkt.getAddress(), pkt.getPort()));
                    report("ESP32 terdaftar: " + espIp);
                }
            }
        } catch (Exception e) {
            if (serverOn) report("Server UDP gagal: " + e.getMessage());
        }
    }

    // ---- Tangkap layar ----
    private void startCapture(int resultCode, Intent data) {
        try {
            stopCaptureOnly();
            thread = new HandlerThread("synclight-capture");
            thread.start();
            handler = new Handler(thread.getLooper());
            MediaProjectionManager mpm =
                (MediaProjectionManager) getSystemService(Context.MEDIA_PROJECTION_SERVICE);
            projection = mpm.getMediaProjection(resultCode, data);
            projection.registerCallback(new ProjectionCallback(this), handler);

            if (prefs != null) {
                if (prefs.capMode == 0) { capW = 320; capH = 180; }
                else if (prefs.capMode == 1) { capW = 1280; capH = 720; }
                else { capW = 1920; capH = 1080; }
            }
            int[][] sizes = {{capW, capH}, {1280, 720}, {640, 360}, {320, 180}};
            Exception lastErr = null;
            for (int[] sz : sizes) {
                try {
                    capW = sz[0]; capH = sz[1];
                    imageReader = ImageReader.newInstance(capW, capH,
                        PixelFormat.RGBA_8888, 2);
                    imageReader.setOnImageAvailableListener(
                        new ImageListener(this), handler);
                    virtualDisplay = projection.createVirtualDisplay(
                        "SyncLight", capW, capH, 320,
                        DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,
                        imageReader.getSurface(), null, handler);
                    if (virtualDisplay != null) { lastErr = null; break; }
                } catch (Exception e) { lastErr = e; }
            }
            if (virtualDisplay == null)
                throw lastErr != null ? lastErr
                    : new Exception("virtual display null");

            PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
            if (pm != null) {
                wakeLock = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "synclight:capture");
                wakeLock.acquire();
            }
            report("Sync jalan: menangkap layar " + capW + "x" + capH +
                   ", output " + (outputMode == 0 ? "LED internal KL25Z"
                                : outputMode == 1 ? "LED strip"
                                : "LED internal + strip") +
                   (usbLed != null && usbLed.connected ? ", KL25Z terhubung"
                                                       : ", KL25Z belum terhubung"));
        } catch (Exception e) {
            report("Gagal mulai tangkap layar: " + e.getMessage());
        }
    }

    void onImage(ImageReader reader) {
        Image image = null;
        try {
            image = reader.acquireLatestImage();
            if (image == null) return;
            long now = System.currentTimeMillis();
            if (now - lastFrameMs < FRAME_MS) return;
            lastFrameMs = now;
            if (prefs == null) prefs = Prefs.load(this);
            byte[] frame = sampleEdges(image, prefs);
            if (frame != null) {
                boolean sent = false;
                boolean wantInternal = outputMode == 0 || outputMode == 2;
                boolean wantStrip = outputMode == 1 || outputMode == 2;
                if (wantStrip) {
                    for (int i = 0; i + 2 < frame.length; i += 3) {
                        frame[i]     = (byte) wb(frame[i] & 0xFF, wbStripR);
                        frame[i + 1] = (byte) wb(frame[i + 1] & 0xFF, wbStripG);
                        frame[i + 2] = (byte) wb(frame[i + 2] & 0xFF, wbStripB);
                    }
                }
                if (usbLed != null && usbLed.connected) {
                    if (wantInternal) {
                        int[] c = samplePoint(image, pointX, pointY);
                        lastR = c[0]; lastG = c[1]; lastB = c[2];
                        sent = usbLed.sendOnboard(wb(c[0], wbIntR), wb(c[1], wbIntG), wb(c[2], wbIntB));
                    }
                    if (wantStrip) sent = usbLed.sendFrame(frame) || sent;
                }
                if (wantStrip && espIp.length() > 0) {
                    sender.send(espIp, frame); sent = true;
                }
                if (sent) framesSent++;
                if (now - lastReportMs > 2000) {
                    lastReportMs = now;
                    report("Sync jalan. Frame terkirim " + framesSent +
                           ", kirim terakhir " + (sent ? "OK" : "GAGAL") +
                           ", KL25Z " + (usbLed != null && usbLed.connected
                               ? "terhubung" : "TIDAK terhubung") +
                           ", output " + outputMode +
                           ", titik RGB(" + lastR + "," + lastG + "," + lastB + ")" +
                           (screenBlack ? " — layar tertangkap HITAM" : ""));
                }
            }
        } catch (Exception e) {
            report("Error frame: " + e.getMessage());
        } finally {
            if (image != null) image.close();
        }
    }

    /** Warna rata-rata di sekitar titik bebas (x,y 0..1000). */
    private int[] samplePoint(Image image, int px, int py) {
        Image.Plane plane = image.getPlanes()[0];
        ByteBuffer buf = plane.getBuffer();
        int rowStride = plane.getRowStride();
        int pixelStride = plane.getPixelStride();
        int w = image.getWidth(), h = image.getHeight();
        int cx = Math.max(0, Math.min(w - 1, px * w / 1000));
        int cy = Math.max(0, Math.min(h - 1, py * h / 1000));
        int rad = 8;
        long r = 0, g = 0, b = 0; int n = 0;
        for (int y = Math.max(0, cy - rad); y <= Math.min(h - 1, cy + rad); y += 2) {
            int rowOff = y * rowStride;
            for (int x = Math.max(0, cx - rad); x <= Math.min(w - 1, cx + rad); x += 2) {
                int off = rowOff + x * pixelStride;
                r += buf.get(off) & 0xFF;
                g += buf.get(off + 1) & 0xFF;
                b += buf.get(off + 2) & 0xFF;
                n++;
            }
        }
        if (n == 0) n = 1;
        return boost((int) (r / n), (int) (g / n), (int) (b / n));
    }

    /** Rata-rata warna tiap zona tepi; urutan LED searah jarum jam dari kiri-atas. */
    private byte[] sampleEdges(Image image, Prefs p) {
        Image.Plane plane = image.getPlanes()[0];
        ByteBuffer buf = plane.getBuffer();
        int rowStride = plane.getRowStride();
        int pixelStride = plane.getPixelStride();
        int w = image.getWidth();
        int h = image.getHeight();
        int depthX = Math.max(4, w / 12);
        int depthY = Math.max(4, h / 12);

        byte[] out = new byte[p.total() * 3];
        int idx = 0;
        long lumSum = 0;
        // atas: kiri -> kanan
        for (int i = 0; i < p.top; i++)
            idx = putZone(out, idx, buf, rowStride, pixelStride,
                w * i / p.top, 0, w * (i + 1) / p.top, depthY);
        // kanan: atas -> bawah
        for (int i = 0; i < p.right; i++)
            idx = putZone(out, idx, buf, rowStride, pixelStride,
                w - depthX, h * i / p.right, w, h * (i + 1) / p.right);
        // bawah: kanan -> kiri
        for (int i = 0; i < p.bottom; i++) {
            int j = p.bottom - 1 - i;
            idx = putZone(out, idx, buf, rowStride, pixelStride,
                w * j / p.bottom, h - depthY, w * (j + 1) / p.bottom, h);
        }
        // kiri: bawah -> atas
        for (int i = 0; i < p.left; i++) {
            int j = p.left - 1 - i;
            idx = putZone(out, idx, buf, rowStride, pixelStride,
                0, h * j / p.left, depthX, h * (j + 1) / p.left);
        }
        for (int i = 0; i < out.length; i++) lumSum += out[i] & 0xFF;
        screenBlack = lumSum < (long) out.length * 4;
        return out;
    }

    private int putZone(byte[] out, int idx, ByteBuffer buf, int rowStride, int pixelStride,
                        int x0, int y0, int x1, int y1) {
        long r = 0, g = 0, b = 0;
        int n = 0;
        int stepX = Math.max(1, (x1 - x0) / 6);
        int stepY = Math.max(1, (y1 - y0) / 6);
        for (int y = y0; y < y1; y += stepY) {
            int rowOff = y * rowStride;
            for (int x = x0; x < x1; x += stepX) {
                int off = rowOff + x * pixelStride;
                r += buf.get(off) & 0xFF;
                g += buf.get(off + 1) & 0xFF;
                b += buf.get(off + 2) & 0xFF;
                n++;
            }
        }
        if (n == 0) n = 1;
        int[] rgb = boost((int) (r / n), (int) (g / n), (int) (b / n));
        out[idx++] = (byte) rgb[0];
        out[idx++] = (byte) rgb[1];
        out[idx++] = (byte) rgb[2];
        return idx;
    }

    /** Naikkan saturasi + gamma supaya warna LED terasa seperti di video. */
    private int[] boost(int r, int g, int b) {
        float[] hsv = new float[3];
        android.graphics.Color.RGBToHSV(r, g, b, hsv);
        hsv[1] = Math.min(1f, hsv[1] * 1.35f);
        hsv[2] = (float) Math.pow(hsv[2], 1.0 / 1.6);
        int c = android.graphics.Color.HSVToColor(hsv);
        return new int[]{android.graphics.Color.red(c),
                         android.graphics.Color.green(c),
                         android.graphics.Color.blue(c)};
    }

    void onProjectionStopped() {
        report("Izin tangkap layar berhenti. Tekan Mulai Sync lagi.");
        stopCaptureOnly();
    }

    private void stopCaptureOnly() {
        try { if (virtualDisplay != null) virtualDisplay.release(); } catch (Exception ignored) {}
        try { if (imageReader != null) imageReader.close(); } catch (Exception ignored) {}
        try { if (projection != null) projection.stop(); } catch (Exception ignored) {}
        virtualDisplay = null; imageReader = null; projection = null;
        if (wakeLock != null && wakeLock.isHeld()) wakeLock.release();
        wakeLock = null;
    }

    private void stopEverything() {
        running = false;
        serverOn = false;
        try { if (serverSocket != null) serverSocket.close(); } catch (Exception ignored) {}
        stopCaptureOnly();
        if (thread != null) thread.quitSafely();
        report("SyncLight berhenti.");
    }

    @Override
    public void onDestroy() {
        stopEverything();
        super.onDestroy();
    }

    // Kelas bernama (bukan anonim) supaya aman di d8 lama.
    static class ServerRunnable implements Runnable {
        private final CaptureService svc;
        ServerRunnable(CaptureService svc) { this.svc = svc; }
        public void run() { svc.serverLoop(); }
    }

    static class ImageListener implements ImageReader.OnImageAvailableListener {
        private final CaptureService svc;
        ImageListener(CaptureService svc) { this.svc = svc; }
        public void onImageAvailable(ImageReader reader) { svc.onImage(reader); }
    }

    static class ProjectionCallback extends MediaProjection.Callback {
        private final CaptureService svc;
        ProjectionCallback(CaptureService svc) { this.svc = svc; }
        @Override public void onStop() { svc.onProjectionStopped(); }
    }
}

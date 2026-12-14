package id.sagalana.synclight;

import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.hardware.usb.UsbConstants;
import android.hardware.usb.UsbDevice;
import android.hardware.usb.UsbDeviceConnection;
import android.hardware.usb.UsbEndpoint;
import android.hardware.usb.UsbInterface;
import android.hardware.usb.UsbManager;

import java.util.HashMap;

/**
 * Deteksi + kirim frame ke KL25Z SyncLight lewat USB HID vendor.
 * VID 0x15A2, PID 0xA010, report OUT/IN 64 byte (interrupt endpoint).
 */
public class UsbLed {
    public static final int VID = 0x15A2;
    public static final int PID = 0xA010;
    private static final String ACTION_PERMISSION = "id.sagalana.synclight.USB_PERMISSION";

    private final Context ctx;
    private final StatusListener listener;
    private UsbManager manager;
    private UsbDevice device;
    private UsbDeviceConnection conn;
    private UsbInterface iface;
    private UsbEndpoint epOut;
    private UsbEndpoint epIn;
    private int seq = 0;
    public volatile boolean connected = false;
    public volatile String deviceName = "";

    public UsbLed(Context ctx, StatusListener listener) {
        this.ctx = ctx.getApplicationContext();
        this.listener = listener;
        manager = (UsbManager) this.ctx.getSystemService(Context.USB_SERVICE);
    }

    private void report(String s) {
        if (listener != null) listener.onStatus(s);
    }

    /** Cari KL25Z; minta izin USB bila belum diberikan. */
    public boolean scanAndConnect() {
        if (manager == null) { report("USB host tidak tersedia di box ini."); return false; }
        HashMap<String, UsbDevice> list = manager.getDeviceList();
        device = null;
        for (UsbDevice d : list.values()) {
            if (d.getVendorId() == VID && d.getProductId() == PID) { device = d; break; }
        }
        if (device == null) {
            connected = false;
            report("KL25Z SyncLight belum terdeteksi di USB. " +
                   "Colok kabel dari port TARGET KL25Z ke USB Android Box.");
            return false;
        }
        deviceName = device.getDeviceName();
        if (connected && conn != null) return true;  /* jangan buka ulang */
        if (manager.hasPermission(device)) {
            open();
            return connected;
        } else {
            PendingIntent pi = PendingIntent.getBroadcast(ctx, 0,
                new Intent(ACTION_PERMISSION), 0);
            ctx.registerReceiver(new PermissionReceiver(this),
                new IntentFilter(ACTION_PERMISSION));
            manager.requestPermission(device, pi);
            report("KL25Z ditemukan, menunggu izin USB di layar...");
            return false;
        }
    }

    void onPermissionResult(boolean granted) {
        if (granted) open();
        else report("Izin USB ditolak, KL25Z tidak bisa dipakai.");
    }

    private void open() {
        try {
            iface = device.getInterface(0);
            epOut = null; epIn = null;
            for (int i = 0; i < iface.getEndpointCount(); i++) {
                UsbEndpoint ep = iface.getEndpoint(i);
                if (ep.getDirection() == UsbConstants.USB_DIR_OUT) epOut = ep;
                else epIn = ep;
            }
            conn = manager.openDevice(device);
            if (conn == null || epOut == null) {
                report("Gagal membuka KL25Z (endpoint OUT tidak ada).");
                connected = false;
                return;
            }
            if (!conn.claimInterface(iface, true)) {
                report("Gagal claim interface HID KL25Z.");
                connected = false;
                return;
            }
            connected = true;
            report("KL25Z SyncLight terhubung via USB HID (" + deviceName + ").");
        } catch (Exception e) {
            connected = false;
            report("USB error: " + e.getMessage());
        }
    }

    public synchronized boolean sendRaw(byte[] report64) {
        if (!connected || conn == null || epOut == null) return false;
        for (int attempt = 0; attempt < 3; attempt++) {
            int n = conn.bulkTransfer(epOut, report64, 64, 300);
            if (n >= 0) return true;
            try { Thread.sleep(120); } catch (Exception ignored) {}
        }
        /* Timeout sesaat tidak memutus status terhubung; pemanggil
         * berikutnya mencoba lagi / scan ulang. */
        return false;
    }

    public void sendConfig(int leds, int brightness) {
        byte[] r = new byte[64];
        r[0] = 0x02;
        r[1] = (byte) (leds & 0xFF);
        r[2] = (byte) (leds >> 8);
        r[3] = (byte) brightness;
        sendRaw(r);
    }

    /** Warna untuk LED RGB internal KL25Z (tes 1 LED). */
    /** Kirim streaming: timeout pendek, tanpa retry, supaya thread
     *  tangkap layar tidak macet menunggu endpoint. */
    public synchronized boolean sendRawFast(byte[] report64) {
        if (!connected || conn == null || epOut == null) return false;
        return conn.bulkTransfer(epOut, report64, 64, 200) >= 0;
    }

    public boolean sendOnboard(int r, int g, int b) {
        byte[] rep = new byte[64];
        rep[0] = 0x05;
        rep[1] = (byte) r; rep[2] = (byte) g; rep[3] = (byte) b;
        if (sendRawFast(rep)) return true;
        return sendRawFast(rep);   /* satu kali retry */
    }

    /** LED internal kembali jadi indikator status. */
    public void sendOnboardStatus() {
        byte[] rep = new byte[64];
        rep[0] = 0x06;
        sendRaw(rep);
    }

    public void sendTest() {
        byte[] r = new byte[64];
        r[0] = 0x03;
        sendRaw(r);
    }

    /** Frame RGB dikirim per potongan 58 byte, PUSH di potongan terakhir. */
    public synchronized boolean sendFrame(byte[] rgb) {
        if (!connected) return false;
        seq = (seq + 1) & 0xFF;
        int offset = 0;
        while (offset < rgb.length) {
            int chunk = Math.min(58, rgb.length - offset);
            boolean last = offset + chunk >= rgb.length;
            byte[] r = new byte[64];
            r[0] = 0x01;
            r[1] = (byte) seq;
            r[2] = (byte) (offset & 0xFF);
            r[3] = (byte) (offset >> 8);
            r[4] = (byte) chunk;
            r[5] = (byte) (last ? 1 : 0);
            System.arraycopy(rgb, offset, r, 6, chunk);
            if (!sendRawFast(r)) return false;
            offset += chunk;
        }
        return true;
    }

    /** Baca report status IN dari KL25Z; kembalikan jumlah report
     *  HID yang diterima firmware, atau -1 bila tidak membalas. */
    /** Kembalikan {versiFirmware, jumlahReportDiterima} atau null. */
    public int[] readStatus() {
        if (!connected || conn == null || epIn == null) return null;
        byte[] buf = new byte[64];
        int n = conn.bulkTransfer(epIn, buf, 64, 1500);
        if (n < 14 || buf[0] != 'S' || buf[1] != 'L') return null;
        int rx = (buf[10] & 0xFF) | ((buf[11] & 0xFF) << 8)
               | ((buf[12] & 0xFF) << 16) | ((buf[13] & 0xFF) << 24);
        return new int[]{buf[2] & 0xFF, rx};
    }

    static class PermissionReceiver extends BroadcastReceiver {
        private final UsbLed owner;
        PermissionReceiver(UsbLed owner) { this.owner = owner; }
        @Override
        public void onReceive(Context context, Intent intent) {
            boolean granted = intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED, false);
            try { context.unregisterReceiver(this); } catch (Exception ignored) {}
            owner.onPermissionResult(granted);
        }
    }
}

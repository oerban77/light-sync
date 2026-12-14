package id.sagalana.synclight;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.content.res.ColorStateList;
import android.media.projection.MediaProjectionManager;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import android.text.InputType;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.net.InetAddress;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

public class MainActivity extends Activity implements StatusListener {
    private static final int REQ_CAPTURE = 1001;

    private TextView statusView;
    private EditText ipInput, topInput, rightInput, bottomInput, leftInput;
    private TextView posLabel;
    private PointPickerView picker;
    private Button[] outputBtns = new Button[3];
    private int outputMode = 0;
    private int capMode = 2;
    private Button capBtn;
    private TextView mapLabel;
    private final SeekBar[] wbBars = new SeekBar[6];
    private final TextView[] wbLabels = new TextView[6];
    private final int[] wbVals = {100, 100, 100, 100, 100, 100};
    private boolean wbReady = false;
    private boolean whiteTest = false;
    private Button whiteBtn;
    private final DdpSender testSender = new DdpSender();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        CaptureService.listener = this;
        Prefs p = Prefs.load(this);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(40, 20, 40, 20);
        root.setBackgroundColor(Color.rgb(16, 18, 28));

        TextView title = new TextView(this);
        title.setText("SyncLight Box v0.27");
        title.setTextSize(28);
        title.setTextColor(Color.WHITE);
        root.addView(title);

        statusView = new TextView(this);
        statusView.setTextColor(Color.rgb(140, 255, 170));
        statusView.setTextSize(17);
        statusView.setPadding(0, 12, 0, 4);
        statusView.setText(CaptureService.running
            ? "Layanan jalan."
            : "Belum jalan. Tekan Mulai Sync, lalu setujui izin tangkap layar.");
        root.addView(statusView);

        ipInput = field(root, "IP ESP32 (opsional)", p.espIp, false);
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        topInput = field(row, "LED atas", String.valueOf(p.top), true);
        rightInput = field(row, "LED kanan", String.valueOf(p.right), true);
        bottomInput = field(row, "LED bawah", String.valueOf(p.bottom), true);
        leftInput = field(row, "LED kiri", String.valueOf(p.left), true);
        root.addView(row);

        LinearLayout buttons = new LinearLayout(this);
        buttons.setOrientation(LinearLayout.HORIZONTAL);
        Button start = button(buttons, "Mulai Sync");
        Button stop = button(buttons, "Berhenti");
        Button test = button(buttons, "Tes LED");
        Button usb = button(buttons, "Cari KL25Z USB");
        root.addView(buttons);

        outputMode = p.outputMode;
        CaptureService.outputMode = outputMode;
        CaptureService.pointX = p.pointX;
        CaptureService.pointY = p.pointY;
        LinearLayout outRow = new LinearLayout(this);
        outRow.setOrientation(LinearLayout.HORIZONTAL);
        outputBtns[0] = button(outRow, "Output: LED Internal");
        outputBtns[1] = button(outRow, "Output: LED Strip");
        outputBtns[2] = button(outRow, "Output: Keduanya");
        root.addView(outRow);
        LinearLayout capRow = new LinearLayout(this);
        capRow.setOrientation(LinearLayout.HORIZONTAL);
        capMode = p.capMode;
        capBtn = button(capRow, capLabel());
        capBtn.setOnClickListener(new CapClick(this));
        Button devBtn = button(capRow, "Buka Developer options");
        devBtn.setOnClickListener(new DevClick(this));
        whiteBtn = button(capRow, "Tes Putih: OFF");
        whiteBtn.setOnClickListener(new WhiteClick(this));
        root.addView(capRow);
        mapLabel = new TextView(this);
        mapLabel.setTextColor(Color.rgb(190, 198, 220));
        mapLabel.setTextSize(15);
        mapLabel.setPadding(0, 8, 0, 0);
        root.addView(mapLabel);
        updateMapLabel(p);

        wbVals[0] = p.wbIntR; wbVals[1] = p.wbIntG; wbVals[2] = p.wbIntB;
        wbVals[3] = p.wbStripR; wbVals[4] = p.wbStripG; wbVals[5] = p.wbStripB;
        TextView wbTitle = new TextView(this);
        wbTitle.setText("White balance (0-200%): fokus slider, panah kiri/kanan remote menggeser. "
            + "Nyalakan Tes Putih, lalu geser sampai putihnya netral.");
        wbTitle.setTextColor(Color.rgb(190, 198, 220));
        wbTitle.setTextSize(15);
        wbTitle.setPadding(0, 16, 0, 0);
        root.addView(wbTitle);
        String[] wbNames = {"WB Internal R", "WB Internal G", "WB Internal B",
                            "WB Strip R", "WB Strip G", "WB Strip B"};
        for (int r = 0; r < 2; r++) {
            LinearLayout wbRow = new LinearLayout(this);
            wbRow.setOrientation(LinearLayout.HORIZONTAL);
            for (int c = 0; c < 3; c++) {
                int idx = r * 3 + c;
                LinearLayout box = new LinearLayout(this);
                box.setOrientation(LinearLayout.VERTICAL);
                box.setPadding(0, 8, 24, 0);
                wbLabels[idx] = new TextView(this);
                wbLabels[idx].setTextColor(Color.WHITE);
                box.addView(wbLabels[idx]);
                wbBars[idx] = new SeekBar(this);
                wbBars[idx].setMax(200);
                wbBars[idx].setFocusable(true);
                wbBars[idx].setBackground(focusBg());
                wbBars[idx].setLayoutParams(new LinearLayout.LayoutParams(360, 60));
                wbBars[idx].setOnSeekBarChangeListener(new WbListener(this, idx));
                wbBars[idx].setProgress(wbVals[idx]);
                box.addView(wbBars[idx]);
                wbRow.addView(box);
                updateWbLabel(idx);
            }
            root.addView(wbRow);
        }
        applyWbStatics();
        wbReady = true;
        for (int i = 0; i < 3; i++)
            outputBtns[i].setOnClickListener(new OutputClick(this, i));
        updateOutputButtons();

        posLabel = new TextView(this);
        posLabel.setTextColor(Color.rgb(255, 220, 140));
        posLabel.setTextSize(17);
        posLabel.setPadding(0, 20, 0, 8);
        root.addView(posLabel);

        picker = new PointPickerView(this);
        picker.setPoint(p.pointX, p.pointY, false);
        picker.setListener(new PointListener(this));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            720, 405);
        lp.gravity = android.view.Gravity.CENTER_HORIZONTAL;
        root.addView(picker, lp);
        updatePosLabel();

        ScrollView scroll = new ScrollView(this);
        scroll.addView(root);
        setContentView(scroll);

        start.setOnClickListener(new StartClick(this));
        stop.setOnClickListener(new StopClick(this));
        test.setOnClickListener(new TestClick(this));
        usb.setOnClickListener(new UsbClick(this));
        start.requestFocus();
    }

    private EditText field(LinearLayout parent, String label, String value, boolean number) {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(0, 12, 24, 0);
        TextView tv = new TextView(this);
        tv.setText(label);
        tv.setTextColor(Color.rgb(190, 198, 220));
        box.addView(tv);
        EditText et = new EditText(this);
        et.setText(value);
        et.setTextColor(Color.WHITE);
        et.setSingleLine(true);
        et.setFocusable(true);
        et.setBackground(focusBg());
        et.setTextColor(focusText());
        et.setPadding(16, 10, 16, 10);
        if (number) et.setInputType(InputType.TYPE_CLASS_NUMBER);
        box.addView(et);
        parent.addView(box);
        return et;
    }

    private StateListDrawable focusBg() {
        GradientDrawable focused = new GradientDrawable();
        focused.setColor(Color.rgb(255, 145, 0));
        focused.setCornerRadius(14);
        focused.setStroke(5, Color.WHITE);
        GradientDrawable normal = new GradientDrawable();
        normal.setColor(Color.rgb(45, 55, 95));
        normal.setCornerRadius(14);
        normal.setStroke(2, Color.rgb(120, 140, 200));
        StateListDrawable sld = new StateListDrawable();
        sld.addState(new int[]{android.R.attr.state_focused}, focused);
        sld.addState(new int[]{android.R.attr.state_pressed}, focused);
        sld.addState(new int[]{}, normal);
        return sld;
    }

    private ColorStateList focusText() {
        return new ColorStateList(
            new int[][]{{android.R.attr.state_focused}, {}},
            new int[]{Color.BLACK, Color.WHITE});
    }

    private Button button(LinearLayout parent, String text) {
        Button b = new Button(this);
        b.setText(text);
        b.setTextSize(18);
        b.setFocusable(true);
        b.setBackground(focusBg());
        b.setTextColor(focusText());
        b.setPadding(28, 14, 28, 14);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.setMargins(0, 24, 24, 0);
        b.setLayoutParams(lp);
        parent.addView(b);
        return b;
    }

    private String localIp() {
        try {
            WifiManager wm = (WifiManager) getApplicationContext()
                .getSystemService(Context.WIFI_SERVICE);
            if (wm != null) {
                int ip = wm.getConnectionInfo().getIpAddress();
                if (ip != 0) {
                    byte[] bytes = ByteBuffer.allocate(4)
                        .order(ByteOrder.LITTLE_ENDIAN).putInt(ip).array();
                    return InetAddress.getByAddress(bytes).getHostAddress();
                }
            }
        } catch (Exception ignored) {}
        return "IP box";
    }

    private Prefs readPrefs() {
        Prefs p = new Prefs();
        p.espIp = ipInput.getText().toString().trim();
        p.top = parse(topInput, 48);
        p.right = parse(rightInput, 24);
        p.bottom = parse(bottomInput, 48);
        p.left = parse(leftInput, 24);
        p.pointX = picker != null ? picker.getPx() : 500;
        p.pointY = picker != null ? picker.getPy() : 500;
        p.outputMode = outputMode;
        p.capMode = capMode;
        p.testMode = outputMode != 1;
        p.wbIntR = wbVals[0]; p.wbIntG = wbVals[1]; p.wbIntB = wbVals[2];
        p.wbStripR = wbVals[3]; p.wbStripG = wbVals[4]; p.wbStripB = wbVals[5];
        p.save(this);
        CaptureService.pointX = p.pointX;
        CaptureService.pointY = p.pointY;
        CaptureService.outputMode = p.outputMode;
        if (p.espIp.length() > 0) CaptureService.espIp = p.espIp;
        return p;
    }

    @Override
    public void onBackPressed() {
        if (picker != null && picker.isEditing()) {
            picker.setEditing(false);
            return;
        }
        View focused = getCurrentFocus();
        if (focused != null) {
            focused.clearFocus();
            return;
        }
        super.onBackPressed();
    }

    private int parse(EditText et, int def) {
        try {
            int v = Integer.parseInt(et.getText().toString().trim());
            return v > 0 && v <= 500 ? v : def;
        } catch (Exception e) { return def; }
    }

    void updatePosLabel() {
        int x = picker != null ? picker.getPx() : 500;
        int y = picker != null ? picker.getPy() : 500;
        posLabel.setText("Titik LED internal: X " + (x / 10) + "% , Y " + (y / 10) +
            "%  (fokus ke kotak, panah remote menggeser titik)");
    }

    void updateOutputButtons() {
        String[] names = {"LED Internal", "LED Strip", "Keduanya"};
        for (int i = 0; i < 3; i++)
            outputBtns[i].setText((i == outputMode ? "\u25cf " : "\u25cb ") +
                                  "Output: " + names[i]);
    }

    String capLabel() {
        return "Mode tangkap: " + (capMode == 0 ? "320x180"
             : capMode == 1 ? "1280x720" : "1920x1080 (native)") +
             " — ketuk untuk ganti, lalu Mulai Sync ulang";
    }

    void updateMapLabel(Prefs p) {
        int w = capMode == 0 ? 320 : capMode == 1 ? 1280 : 1920;
        int h = capMode == 0 ? 180 : capMode == 1 ? 720 : 1080;
        mapLabel.setText("Pemetaan LED ke tangkapan " + w + "x" + h +
            ": total " + p.total() + " LED — atas " + p.top +
            " (zona " + (w / Math.max(1, p.top)) + " px/LED), kanan " + p.right +
            " (" + (h / Math.max(1, p.right)) + " px), bawah " + p.bottom +
            " (" + (w / Math.max(1, p.bottom)) + " px), kiri " + p.left +
            " (" + (h / Math.max(1, p.left)) + " px). Jumlah LED bisa diubah di kolom atas.");
    }

    private static final String[] WB_NAMES = {"WB Internal R", "WB Internal G", "WB Internal B",
                                              "WB Strip R", "WB Strip G", "WB Strip B"};

    void updateWbLabel(int idx) {
        if (wbLabels[idx] != null)
            wbLabels[idx].setText(WB_NAMES[idx] + " " + wbVals[idx] + "%");
    }

    void applyWbStatics() {
        CaptureService.wbIntR = wbVals[0];
        CaptureService.wbIntG = wbVals[1];
        CaptureService.wbIntB = wbVals[2];
        CaptureService.wbStripR = wbVals[3];
        CaptureService.wbStripG = wbVals[4];
        CaptureService.wbStripB = wbVals[5];
    }

    void onWbChanged(int idx, int val) {
        wbVals[idx] = val;
        updateWbLabel(idx);
        applyWbStatics();
        if (!wbReady) return;
        readPrefs();
        if (whiteTest) sendWhite();
    }

    void onWhiteClicked() {
        whiteTest = !whiteTest;
        whiteBtn.setText(whiteTest ? "Tes Putih: ON" : "Tes Putih: OFF");
        if (whiteTest) {
            applyStatus("Tes Putih ON: LED internal + strip putih penuh. "
                + "Geser slider WB sampai putih netral (tidak pink/hijau/biru).");
            sendWhite();
        } else {
            applyStatus("Tes Putih OFF.");
        }
    }

    void sendWhite() {
        Prefs p = readPrefs();
        new Thread(new WhiteRunnable(this, p.total(), p.espIp)).start();
    }

    void runWhite(int total, String host) {
        UsbLed usb = CaptureService.usbLed;
        if (usb != null && usb.connected) {
            usb.sendConfig(total, 160);
            usb.sendOnboard(CaptureService.wb(255, wbVals[0]),
                            CaptureService.wb(255, wbVals[1]),
                            CaptureService.wb(255, wbVals[2]));
            byte[] frame = new byte[total * 3];
            for (int i = 0; i < total; i++) {
                frame[i * 3]     = (byte) CaptureService.wb(255, wbVals[3]);
                frame[i * 3 + 1] = (byte) CaptureService.wb(255, wbVals[4]);
                frame[i * 3 + 2] = (byte) CaptureService.wb(255, wbVals[5]);
            }
            usb.sendFrame(frame);
        }
        if (host != null && host.length() > 0) {
            byte[] frame = new byte[total * 3];
            for (int i = 0; i < total; i++) {
                frame[i * 3]     = (byte) CaptureService.wb(255, wbVals[3]);
                frame[i * 3 + 1] = (byte) CaptureService.wb(255, wbVals[4]);
                frame[i * 3 + 2] = (byte) CaptureService.wb(255, wbVals[5]);
            }
            testSender.send(host, frame);
        }
    }

    void onDevClicked() {
        applyStatus("Jangan aktifkan Disable HW overlays. Setting itu dapat "
            + "membuat layar Android TV tidak tampil. Jika sudah aktif, "
            + "matikan di Developer options lalu restart perangkat.");
        try {
            startActivity(new Intent(android.provider.Settings.ACTION_APPLICATION_DEVELOPMENT_SETTINGS));
        } catch (Exception e) {
            try { startActivity(new Intent(android.provider.Settings.ACTION_SETTINGS)); }
            catch (Exception e2) { applyStatus("Gagal membuka Settings: " + e2); }
        }
    }

    void onCapClicked() {
        capMode = (capMode + 1) % 3;
        capBtn.setText(capLabel());
        Prefs p = readPrefs();
        updateMapLabel(p);
        onStatus("Mode tangkap diganti. Tekan Berhenti lalu Mulai Sync lagi.");
    }

    void onOutputClicked(int mode) {
        outputMode = mode;
        updateOutputButtons();
        readPrefs();
        if (mode == 1 && CaptureService.usbLed != null &&
            CaptureService.usbLed.connected)
            CaptureService.usbLed.sendOnboardStatus();
        onStatus(mode == 0 ? "Output ke LED internal KL25Z, warna dari titik kotak."
               : mode == 1 ? "Output ke LED strip, warna tepi layar."
               : "Output ke LED internal dan LED strip sekaligus.");
    }

    void onPointChanged(int x, int y) {
        updatePosLabel();
        readPrefs();
    }

    void onStartClicked() {
        onStatus("Mulai Sync ditekan, meminta izin tangkap layar...");
        readPrefs();
        try {
            MediaProjectionManager mpm =
                (MediaProjectionManager) getSystemService(Context.MEDIA_PROJECTION_SERVICE);
            startActivityForResult(mpm.createScreenCaptureIntent(), REQ_CAPTURE);
        } catch (Exception e) {
            onStatus("Gagal meminta izin tangkap layar: " + e.getMessage());
        }
    }

    void onStopClicked() {
        Intent i = new Intent(this, CaptureService.class);
        i.setAction(CaptureService.ACTION_STOP);
        startService(i);
        onStatus("Berhenti.");
    }

    void onUsbClicked() {
        onStatus("Mencari KL25Z di USB...");
        Prefs p = readPrefs();
        if (CaptureService.usbLed == null)
            CaptureService.usbLed = new UsbLed(this, this);
        boolean ok = CaptureService.usbLed.scanAndConnect();
        if (ok && CaptureService.usbLed.connected) {
            CaptureService.usbLed.sendConfig(p.total(), 160);
            onStatus("KL25Z terhubung via USB HID, config " + p.total() + " LED terkirim.");
        }
    }

    void onTestClicked() {
        final Prefs p = readPrefs();
        if (CaptureService.usbLed == null)
            CaptureService.usbLed = new UsbLed(this, this);
        if (!CaptureService.usbLed.connected)
            CaptureService.usbLed.scanAndConnect();
        if (CaptureService.usbLed.connected) {
            onStatus("Tes LED internal KL25Z: merah, hijau, biru, putih...");
            Thread t = new Thread(new OnboardTestRunnable(this, p.total()));
            t.setDaemon(true);
            t.start();
            return;
        }
        final String host = p.espIp.length() > 0 ? p.espIp : CaptureService.espIp;
        if (host == null || host.length() == 0) {
            onStatus("IP ESP32 belum diketahui. Isi IP-nya, atau nyalakan ESP32 " +
                     "supaya mendaftar ke port 4049 (tekan Mulai Sync dulu).");
            return;
        }
        onStatus("Tes LED ke " + host + " : merah, hijau, biru...");
        Thread t = new Thread(new TestRunnable(this, host, p.total()));
        t.setDaemon(true);
        t.start();
    }

    void runTest(String host, int total) {
        int[][] cols = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
        for (int[] c : cols) {
            byte[] frame = new byte[total * 3];
            for (int i = 0; i < total; i++) {
                frame[i * 3] = (byte) c[0];
                frame[i * 3 + 1] = (byte) c[1];
                frame[i * 3 + 2] = (byte) c[2];
            }
            for (int k = 0; k < 20; k++) {
                testSender.send(host, frame);
                try { Thread.sleep(50); } catch (InterruptedException ignored) {}
            }
        }
        onStatus("Tes LED selesai.");
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQ_CAPTURE) return;
        if (resultCode != RESULT_OK || data == null) {
            onStatus("Izin tangkap layar ditolak, sync tidak jalan.");
            return;
        }
        Intent i = new Intent(this, CaptureService.class);
        i.setAction(CaptureService.ACTION_START);
        i.putExtra(CaptureService.EXTRA_RESULT_CODE, resultCode);
        i.putExtra(CaptureService.EXTRA_RESULT_DATA, data);
        startService(i);
        onStatus("Sync dimulai. Buka aplikasi tontonanmu; LED mengikuti warna tepi layar.");
    }

    @Override
    public void onStatus(final String text) {
        runOnUiThread(new StatusRunnable(this, text));
    }

    void applyStatus(String text) {
        if (statusView != null) statusView.setText(text);
    }

    static class StartClick implements View.OnClickListener {
        private final MainActivity a;
        StartClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onStartClicked(); }
    }
    static class StopClick implements View.OnClickListener {
        private final MainActivity a;
        StopClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onStopClicked(); }
    }
    static class UsbClick implements View.OnClickListener {
        private final MainActivity a;
        UsbClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onUsbClicked(); }
    }
    static class WbListener implements SeekBar.OnSeekBarChangeListener {
        private final MainActivity a; private final int idx;
        WbListener(MainActivity a, int idx) { this.a = a; this.idx = idx; }
        public void onProgressChanged(SeekBar sb, int progress, boolean fromUser) {
            a.onWbChanged(idx, progress);
        }
        public void onStartTrackingTouch(SeekBar sb) {}
        public void onStopTrackingTouch(SeekBar sb) {}
    }
    static class WhiteClick implements View.OnClickListener {
        private final MainActivity a;
        WhiteClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onWhiteClicked(); }
    }
    static class WhiteRunnable implements Runnable {
        private final MainActivity a; private final int total; private final String host;
        WhiteRunnable(MainActivity a, int total, String host) {
            this.a = a; this.total = total; this.host = host;
        }
        public void run() { a.runWhite(total, host); }
    }
    static class DevClick implements View.OnClickListener {
        private final MainActivity a;
        DevClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onDevClicked(); }
    }
    static class CapClick implements View.OnClickListener {
        private final MainActivity a;
        CapClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onCapClicked(); }
    }
    static class OutputClick implements View.OnClickListener {
        private final MainActivity a; private final int mode;
        OutputClick(MainActivity a, int mode) { this.a = a; this.mode = mode; }
        public void onClick(View v) { a.onOutputClicked(mode); }
    }
    static class PointListener implements PointPickerView.Listener {
        private final MainActivity a;
        PointListener(MainActivity a) { this.a = a; }
        public void onPointChanged(int x, int y) { a.onPointChanged(x, y); }
    }
    static class OnboardTestRunnable implements Runnable {
        private final MainActivity a; private final int total;
        OnboardTestRunnable(MainActivity a, int total) { this.a = a; this.total = total; }
        public void run() {
            UsbLed usb = CaptureService.usbLed;
            boolean ok = true;
            usb.sendConfig(total, 160);
            int[][] cols = {{255,0,0},{0,255,0},{0,0,255},{255,255,255}};
            for (int i = 0; i < cols.length && ok; i++) {
                byte[] rep = new byte[64];
                rep[0] = 0x05;
                rep[1] = (byte) CaptureService.wb(cols[i][0], a.wbVals[0]);
                rep[2] = (byte) CaptureService.wb(cols[i][1], a.wbVals[1]);
                rep[3] = (byte) CaptureService.wb(cols[i][2], a.wbVals[2]);
                ok = usb.sendRaw(rep);
                try { Thread.sleep(800); } catch (Exception ignored) {}
            }
            if (ok) {
                int[] st = usb.readStatus();
                if (st != null)
                    a.onStatus("Tes LED OK, firmware v0." + st[0] + " menerima " + st[1] +
                               " report HID. LED internal harus merah-hijau-biru-putih.");
                else
                    a.onStatus("Tes LED terkirim, tapi KL25Z tidak membalas status IN.");
            } else {
                a.onStatus("Tes LED GAGAL kirim HID. Cabut-colok KL25Z lalu Cari KL25Z USB lagi.");
            }
        }
    }
    static class TestClick implements View.OnClickListener {
        private final MainActivity a;
        TestClick(MainActivity a) { this.a = a; }
        public void onClick(View v) { a.onTestClicked(); }
    }
    static class TestRunnable implements Runnable {
        private final MainActivity a;
        private final String host;
        private final int total;
        TestRunnable(MainActivity a, String host, int total) {
            this.a = a; this.host = host; this.total = total;
        }
        public void run() { a.runTest(host, total); }
    }
    static class StatusRunnable implements Runnable {
        private final MainActivity a;
        private final String text;
        StatusRunnable(MainActivity a, String text) { this.a = a; this.text = text; }
        public void run() { a.applyStatus(text); }
    }
}

package id.sagalana.synclight;

import android.content.Context;
import android.content.SharedPreferences;

public class Prefs {
    public String espIp;
    public int top, right, bottom, left;
    public int testPos;        /* indeks LED untuk tes LED internal KL25Z */
    public boolean testMode;   /* LED internal menampilkan warna posisi tes */
    public int pointX, pointY; /* titik sampling bebas 0..1000 */
    public int outputMode;     /* 0=LED internal, 1=LED strip, 2=keduanya */
    public int capMode;        /* 0=320x180, 1=1280x720, 2=1920x1080 */
    public int wbIntR, wbIntG, wbIntB;       /* white balance LED internal %, 0..200 */
    public int wbStripR, wbStripG, wbStripB; /* white balance LED strip %, 0..200 */

    public int total() { return top + right + bottom + left; }

    public static Prefs load(Context ctx) {
        SharedPreferences sp = ctx.getSharedPreferences("synclight", Context.MODE_PRIVATE);
        Prefs p = new Prefs();
        p.espIp = sp.getString("espIp", "");
        p.top = sp.getInt("top", 48);
        p.right = sp.getInt("right", 24);
        p.bottom = sp.getInt("bottom", 48);
        p.left = sp.getInt("left", 24);
        p.testPos = sp.getInt("testPos", 24);
        p.testMode = sp.getBoolean("testMode", true);
        p.pointX = sp.getInt("pointX", 500);
        p.pointY = sp.getInt("pointY", 500);
        p.outputMode = sp.getInt("outputMode", 0);
        p.capMode = sp.getInt("capMode", 2);
        p.wbIntR = sp.getInt("wbIntR", 100);
        p.wbIntG = sp.getInt("wbIntG", 100);
        p.wbIntB = sp.getInt("wbIntB", 100);
        p.wbStripR = sp.getInt("wbStripR", 100);
        p.wbStripG = sp.getInt("wbStripG", 100);
        p.wbStripB = sp.getInt("wbStripB", 100);
        return p;
    }

    public void save(Context ctx) {
        ctx.getSharedPreferences("synclight", Context.MODE_PRIVATE).edit()
            .putString("espIp", espIp)
            .putInt("top", top).putInt("right", right)
            .putInt("bottom", bottom).putInt("left", left)
            .putInt("testPos", testPos).putBoolean("testMode", testMode)
            .putInt("pointX", pointX).putInt("pointY", pointY)
            .putInt("outputMode", outputMode).putInt("capMode", capMode)
            .putInt("wbIntR", wbIntR).putInt("wbIntG", wbIntG).putInt("wbIntB", wbIntB)
            .putInt("wbStripR", wbStripR).putInt("wbStripG", wbStripG).putInt("wbStripB", wbStripB)
            .apply();
    }
}

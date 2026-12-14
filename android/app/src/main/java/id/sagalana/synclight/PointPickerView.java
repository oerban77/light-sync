package id.sagalana.synclight;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

/** Kotak layar TV untuk memilih titik sampling bebas (x,y 0..1000).
 *  Remote: fokus ke kotak, panah D-pad menggeser titik.
 *  Sentuh/klik: titik pindah ke posisi sentuh. */
public class PointPickerView extends View {
    public interface Listener { void onPointChanged(int x, int y); }

    private int px = 500, py = 500;
    private boolean editing = false;

    public boolean isEditing() { return editing; }
    public void setEditing(boolean e) { editing = e; invalidate(); }
    private Listener listener;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);

    public PointPickerView(Context c) {
        super(c);
        setFocusable(true);
        setFocusableInTouchMode(true);
    }

    public void setListener(Listener l) { listener = l; }
    public int getPx() { return px; }
    public int getPy() { return py; }

    public void setPoint(int x, int y, boolean notify) {
        px = Math.max(0, Math.min(1000, x));
        py = Math.max(0, Math.min(1000, y));
        invalidate();
        if (notify && listener != null) listener.onPointChanged(px, py);
    }

    @Override
    protected void onMeasure(int wSpec, int hSpec) {
        int w = MeasureSpec.getSize(wSpec);
        if (w <= 0) w = 720;
        w = Math.min(w, 720);
        setMeasuredDimension(w, w * 9 / 16);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        int w = getWidth(), h = getHeight();
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(Color.rgb(28, 34, 58));
        canvas.drawRect(0, 0, w, h, paint);
        // garis bantu per 25%
        paint.setColor(Color.rgb(70, 82, 120));
        paint.setStrokeWidth(2);
        for (int i = 1; i < 4; i++) {
            canvas.drawLine(w * i / 4f, 0, w * i / 4f, h, paint);
            canvas.drawLine(0, h * i / 4f, w, h * i / 4f, paint);
        }
        // bingkai: oranye bila fokus remote di kotak ini
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(isFocused() ? 10 : 4);
        paint.setColor(editing ? Color.rgb(255, 60, 60)
                       : isFocused() ? Color.rgb(255, 145, 0)
                       : Color.rgb(140, 155, 200));
        canvas.drawRect(5, 5, w - 5, h - 5, paint);
        // penanda titik
        float cx = w * px / 1000f, cy = h * py / 1000f;
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(Color.WHITE);
        canvas.drawCircle(cx, cy, 22, paint);
        paint.setColor(Color.rgb(255, 145, 0));
        canvas.drawCircle(cx, cy, 15, paint);
        paint.setStrokeWidth(5);
        paint.setColor(Color.WHITE);
        canvas.drawLine(cx - 44, cy, cx - 26, cy, paint);
        canvas.drawLine(cx + 26, cy, cx + 44, cy, paint);
        canvas.drawLine(cx, cy - 44, cx, cy - 26, paint);
        canvas.drawLine(cx, cy + 26, cx, cy + 44, paint);
        paint.setStyle(Paint.Style.FILL);
        paint.setTextSize(26);
        paint.setColor(Color.rgb(190, 198, 220));
        canvas.drawText(editing
            ? "Mode geser titik: panah = geser, Back/OK = selesai"
            : "Kotak layar TV — tekan OK untuk geser titik", 20, 40, paint);
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (!editing) {
            if (keyCode == KeyEvent.KEYCODE_DPAD_CENTER ||
                keyCode == KeyEvent.KEYCODE_ENTER) {
                setEditing(true);
                return true;
            }
            return super.onKeyDown(keyCode, event);
        }
        int step = 25;
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_LEFT:  setPoint(px - step, py, true); return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT: setPoint(px + step, py, true); return true;
            case KeyEvent.KEYCODE_DPAD_UP:    setPoint(px, py - step, true); return true;
            case KeyEvent.KEYCODE_DPAD_DOWN:  setPoint(px, py + step, true); return true;
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_BACK:
                setEditing(false);
                return true;
            default: return super.onKeyDown(keyCode, event);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (e.getAction() == MotionEvent.ACTION_DOWN ||
            e.getAction() == MotionEvent.ACTION_MOVE) {
            requestFocus();
            setPoint((int) (e.getX() * 1000 / Math.max(1, getWidth())),
                     (int) (e.getY() * 1000 / Math.max(1, getHeight())), true);
            return true;
        }
        return super.onTouchEvent(e);
    }

    @Override
    protected void onFocusChanged(boolean focused, int dir,
                                  android.graphics.Rect prev) {
        super.onFocusChanged(focused, dir, prev);
        invalidate();
    }
}

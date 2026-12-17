package dz.elbahdja.algiers;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

/** A tappable native map of the playable Algiers region; taps place the engine waypoint. */
final class AlgiersWorldMap {
    static void open(Activity activity, AlgiersHudOverlay hud) {
        LinearLayout root = new LinearLayout(activity);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(activity, 12), dp(activity, 10), dp(activity, 12), dp(activity, 10));
        root.setBackgroundColor(0xFF08131F);
        TextView heading = new TextView(activity);
        heading.setText("🗺️ خريطة الجزائر · اضغط لتحديد وجهتك");
        heading.setTextColor(0xFFFFD34F); heading.setTextSize(17); heading.setTypeface(Typeface.DEFAULT_BOLD);
        heading.setGravity(Gravity.CENTER); root.addView(heading, new LinearLayout.LayoutParams(-1, dp(activity, 42)));
        MapCanvas map = new MapCanvas(activity, hud);
        root.addView(map, new LinearLayout.LayoutParams(-1, 0, 1f));
        LinearLayout actions = new LinearLayout(activity);
        Button clear = new Button(activity); clear.setText("إلغاء العلامة"); clear.setAllCaps(false);
        clear.setOnClickListener(v -> { NativeBridge.nativeSetCustomWaypoint(0, 0, false); hud.setCustomWaypoint(0, 0, false); map.clear(); });
        Button close = new Button(activity); close.setText("رجوع للعبة"); close.setAllCaps(false);
        actions.addView(clear, new LinearLayout.LayoutParams(0, dp(activity, 48), 1f));
        actions.addView(close, new LinearLayout.LayoutParams(0, dp(activity, 48), 1f));
        root.addView(actions);
        AlertDialog dialog = new AlertDialog.Builder(activity).setView(root).create();
        close.setOnClickListener(v -> dialog.dismiss());
        dialog.show();
        dialog.getWindow().setLayout(Math.min(activity.getResources().getDisplayMetrics().widthPixels - dp(activity, 20), dp(activity, 780)),
                Math.min(activity.getResources().getDisplayMetrics().heightPixels - dp(activity, 24), dp(activity, 600)));
    }

    private static int dp(Activity a, float n) { return (int)(n * a.getResources().getDisplayMetrics().density + 0.5f); }

    private static final class MapCanvas extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float markerX = Float.NaN, markerY = Float.NaN;
        private final AlgiersHudOverlay hud;
        MapCanvas(Activity a, AlgiersHudOverlay hud) { super(a); this.hud = hud; setBackgroundColor(0xFF173A47); setLayerType(View.LAYER_TYPE_SOFTWARE, null); }
        void clear() { markerX = markerY = Float.NaN; invalidate(); }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            float w = getWidth(), h = getHeight();
            // Sea to the north; land and coastline reflect the north-coast playable area.
            p.setColor(0xFF12688A); c.drawRect(0, 0, w, h * .24f, p);
            p.setColor(0xFF9EBD91);
            Path coast = new Path(); coast.moveTo(0, h * .30f); coast.cubicTo(w * .24f, h * .18f, w * .48f, h * .37f, w * .68f, h * .27f); coast.cubicTo(w * .82f, h * .21f, w * .91f, h * .33f, w, h * .26f); coast.lineTo(w, h); coast.lineTo(0, h); coast.close(); c.drawPath(coast, p);
            p.setStrokeWidth(Math.max(2, w * .006f)); p.setColor(0xFFFFE6A0);
            for (int i = 0; i < 5; i++) {
                float y = h * (.39f + i * .115f); c.drawLine(w * .04f, y, w * .97f, y - h * .035f, p);
            }
            p.setColor(0xFFD4D8C1); p.setStrokeWidth(Math.max(1, w * .003f));
            for (int i = 0; i < 7; i++) {
                float x = w * (.08f + i * .14f); c.drawLine(x, h * .32f, x + w * .025f, h * .98f, p);
            }
            label(c, "البحر الأبيض المتوسط", w * .50f, h * .12f, 0xFFE9F8FF, w * .038f);
            label(c, "باب الوادي", w * .16f, h * .42f, 0xFF173328, w * .033f);
            label(c, "القصبة", w * .36f, h * .48f, 0xFF173328, w * .034f);
            label(c, "الجزائر الوسطى", w * .57f, h * .49f, 0xFF173328, w * .034f);
            label(c, "الحراش", w * .82f, h * .58f, 0xFF173328, w * .034f);
            label(c, "بولوغين", w * .19f, h * .63f, 0xFF173328, w * .032f);
            dot(c, w * .50f, h * .59f, 0xFFFFD34F, w * .012f);
            label(c, "ساحة الشهداء", w * .50f, h * .66f, 0xFF49330B, w * .028f);
            if (!Float.isNaN(markerX)) {
                p.setColor(0xFF13C9FF); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(4); c.drawCircle(markerX, markerY, w * .026f, p);
                p.setStyle(Paint.Style.FILL); dot(c, markerX, markerY, 0xFF13C9FF, w * .010f);
                label(c, "وجهتك", markerX, markerY - w * .04f, 0xFF064253, w * .027f);
            }
            label(c, "اضغط على الخريطة لوضع waypoint", w * .50f, h * .95f, 0xFF214A37, w * .028f);
        }
        private void label(Canvas c, String s, float x, float y, int color, float size) {
            p.setStyle(Paint.Style.FILL); p.setColor(color); p.setTextSize(Math.max(11, size)); p.setTypeface(Typeface.create("sans-serif", Typeface.BOLD)); p.setTextAlign(Paint.Align.CENTER); c.drawText(s, x, y, p);
        }
        private void dot(Canvas c, float x, float y, int color, float radius) { p.setStyle(Paint.Style.FILL); p.setColor(color); c.drawCircle(x, y, Math.max(4, radius), p); }
        @Override public boolean onTouchEvent(android.view.MotionEvent e) {
            if (e.getAction() == android.view.MotionEvent.ACTION_UP) {
                float top = getHeight() * .24f;
                float nx = Math.max(0, Math.min(1, e.getX() / Math.max(1, getWidth())));
                float ny = Math.max(0, Math.min(1, (e.getY() - top) / Math.max(1, getHeight() - top)));
                // Same bounded world coordinate space enforced by NativeEngine.
                float x = -520f + nx * 1200f;
                float z = -430f + ny * 950f;
                markerX = e.getX(); markerY = e.getY();
                NativeBridge.nativeSetCustomWaypoint(x, z, true);
                if (hud != null) hud.setCustomWaypoint(x, z, true);
                invalidate(); return true;
            }
            return true;
        }
    }
}

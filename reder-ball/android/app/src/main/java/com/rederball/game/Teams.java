package com.rederball.game;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;

/** أندية جزائرية حقيقية + شعارات مرسومة إجرائياً (درع + حروف). */
public final class Teams {

    public static final class Club {
        public final String name, code, city;
        public final int primary, secondary, kit, shorts;
        public Club(String name, String code, String city, int primary, int secondary,
                    int kit, int shorts) {
            this.name = name; this.code = code; this.city = city;
            this.primary = primary; this.secondary = secondary;
            this.kit = kit; this.shorts = shorts;
        }
    }

    public static final Club[] ALL = {
        new Club("مولودية الجزائر", "MCA", "الجزائر", 0xD51B24, 0x0B7A3B, 0xD51B24, 0xFFFFFF),
        new Club("اتحاد العاصمة", "USMA", "الجزائر", 0xC8102E, 0xFFFFFF, 0xC8102E, 0x111111),
        new Club("شبيبة القبائل", "JSK", "تيزي وزو", 0xF4C20D, 0x0B7A3B, 0xF4C20D, 0x0B7A3B),
        new Club("شبيبة بلووزداد", "CRB", "الجزائر", 0xE30613, 0xFFFFFF, 0xE30613, 0xFFFFFF),
        new Club("وفاق سطيف", "ESS", "سطيف", 0xE21A22, 0x111111, 0xE21A22, 0x111111),
        new Club("مولودية وهران", "MCO", "وهران", 0xD0121A, 0xFFFFFF, 0xD0121A, 0x1B1B1B),
        new Club("اتحاد بسكرة", "USB", "بسكرة", 0x1E88E5, 0xFFFFFF, 0x1E88E5, 0xFFFFFF),
        new Club("نجم حمام لغريب", "NHL", "غرداية", 0x2E7D32, 0xF9A825, 0x2E7D32, 0xF9A825),
        new Club("شبيبة سكيكدة", "CSS", "سكيكدة", 0x6A1B9A, 0xFFFFFF, 0x6A1B9A, 0xFFFFFF),
        new Club("اتحاد الحراش", "USH", "الجزائر", 0x00838F, 0xFFFFFF, 0x00838F, 0x111111),
        new Club("مولودية قسنطينة", "MCO2", "قسنطينة", 0xF57C00, 0x212121, 0xF57C00, 0x212121),
        new Club("دفاع تاجنانت", "DRT", "تيزي وزو", 0x5D4037, 0xFFEB3B, 0x5D4037, 0xFFEB3B),
    };

    /** درع مرسوم بحجم size (يُعاد استخدامه كشعار في الواجهة). */
    public static Bitmap badge(Club c, int size) {
        Bitmap bm = Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888);
        Canvas cv = new Canvas(bm);
        float w = size, pad = w * 0.06f;

        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        // خلفية متدرجة داخل الدرع
        // درع بمضلّع (lineTo فقط — يعمل على كل إصدارات android.jar)
        Path shield = new Path();
        shield.moveTo(pad, pad);
        shield.lineTo(w - pad, pad);
        shield.lineTo(w - pad, w * 0.55f);
        shield.lineTo(w * 0.78f, w * 0.82f);
        shield.lineTo(w * 0.5f, w - pad);
        shield.lineTo(w * 0.22f, w * 0.82f);
        shield.lineTo(pad, w * 0.55f);
        shield.close();
        p.setShader(new LinearGradient(0, 0, 0, w, c.primary, c.secondary, Shader.TileMode.CLAMP));
        cv.drawPath(shield, p);
        p.setShader(null);
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(w * 0.045f);
        p.setColor(Color.WHITE);
        cv.drawPath(shield, p);

        // شريط علوي باللون الفرعي
        p.setStyle(Paint.Style.FILL);
        p.setColor(c.secondary);
        cv.save();
        cv.clipPath(shield);
        cv.drawRect(0, 0, w, w * 0.30f, p);
        cv.restore();

        // الحروف
        p.setColor(Color.WHITE);
        p.setTextAlign(Paint.Align.CENTER);
        p.setShadowLayer(w * 0.03f, 0, 0, 0xAA000000);
        p.setTextSize(w * 0.34f);
        p.setFakeBoldText(true);
        Paint.FontMetrics fm = p.getFontMetrics();
        float cy = w * 0.30f - (fm.ascent + fm.descent) / 2f;
        cv.drawText(c.code.substring(0, Math.min(3, c.code.length())), w / 2f, cy, p);

        // النجمة أعلى الدرع
        p.setColor(0xFFD4AF37);
        float sx = w / 2f, sy = w * 0.62f, r = w * 0.10f;
        Path star = new Path();
        for (int i = 0; i < 10; i++) {
            double ang = -Math.PI / 2 + i * Math.PI / 5;
            float rr = (i % 2 == 0) ? r : r * 0.45f;
            float x = sx + (float) (Math.cos(ang) * rr);
            float y = sy + (float) (Math.sin(ang) * rr);
            if (i == 0) star.moveTo(x, y); else star.lineTo(x, y);
        }
        star.close();
        cv.drawPath(star, p);
        return bm;
    }

    /** قميص اللاعب: مخطط مربعات/شرائط حسب النادي. */
    public static int kitColor(Club c, int slot) {
        if (slot == 0) { // حارس بلون مختلف
            int g = (c.primary & 0xFEFEFE) ^ 0x7F7F7F;
            return 0xFF00A86B ^ (g & 0x00FFFFFF);
        }
        return c.kit;
    }
}

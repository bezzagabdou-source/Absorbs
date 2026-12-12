package dz.elbahdja.algiers;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/** Native in-game phone UI: contacts, local message threads, and a call log. */
final class AlgiersPhoneApp {
    interface Actions {
        void call(String contact);
        void subtitle(String arabic, String english);
    }

    private static final int GOLD = 0xFFFFD34F;
    private static final int INK = 0xFF08131F;
    private final Activity activity;
    private final Actions actions;
    private AlertDialog dialog;
    private LinearLayout body;
    private String selectedContact = "خالتي زهرة";
    private int activeTab;

    private AlgiersPhoneApp(Activity activity, Actions actions) {
        this.activity = activity;
        this.actions = actions;
    }

    static void open(Activity activity, Actions actions) {
        new AlgiersPhoneApp(activity, actions).show();
    }

    private void show() {
        LinearLayout root = new LinearLayout(activity);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(16), dp(12), dp(16), dp(12));
        root.setBackgroundColor(INK);
        TextView title = label("📱  تليفون حومتي", 21, GOLD, true);
        title.setGravity(Gravity.CENTER);
        root.addView(title, new LinearLayout.LayoutParams(-1, dp(44)));
        TextView carrier = label("شبكة دزاير · جهات الاتصال والرسائل والمكالمات", 12, 0xFFB7CAD9, false);
        carrier.setGravity(Gravity.CENTER);
        root.addView(carrier, new LinearLayout.LayoutParams(-1, dp(30)));

        LinearLayout tabs = new LinearLayout(activity);
        tabs.setOrientation(LinearLayout.HORIZONTAL);
        String[] names = {"جهات الاتصال", "الرسائل", "المكالمات"};
        for (int i = 0; i < names.length; i++) {
            final int tab = i;
            Button b = button(names[i]);
            b.setOnClickListener(v -> { activeTab = tab; render(); });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, dp(42), 1f);
            lp.setMargins(dp(3), dp(4), dp(3), dp(6));
            tabs.addView(b, lp);
        }
        root.addView(tabs);
        ScrollView scroll = new ScrollView(activity);
        body = new LinearLayout(activity);
        body.setOrientation(LinearLayout.VERTICAL);
        scroll.addView(body);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1f));

        dialog = new AlertDialog.Builder(activity).setView(root).setNegativeButton("إغلاق", (d, w) -> d.dismiss()).create();
        dialog.show();
        dialog.getWindow().setLayout(Math.min(activity.getResources().getDisplayMetrics().widthPixels - dp(30), dp(540)), dp(490));
        render();
    }

    private void render() {
        body.removeAllViews();
        if (activeTab == 0) contacts();
        else if (activeTab == 1) messages();
        else calls();
    }

    private void contacts() {
        String[][] people = {
            {"خالتي زهرة", "العائلة · باب الوادي"}, {"مراد", "صاحبك · القصبة"},
            {"ياسين", "الميكانيكي · الحراش"}, {"ليلى", "صديقة · الجزائر الوسطى"},
            {"سي الطاهر", "مقهى الحومة · بولوغين"}
        };
        for (String[] p : people) {
            LinearLayout row = card();
            LinearLayout text = new LinearLayout(activity); text.setOrientation(LinearLayout.VERTICAL);
            text.addView(label("👤  " + p[0], 16, Color.WHITE, true));
            text.addView(label(p[1], 12, 0xFF9BB0C2, false));
            row.addView(text, new LinearLayout.LayoutParams(0, -2, 1f));
            Button call = button("اتصال"); call.setOnClickListener(v -> { selectedContact = p[0]; actions.call(p[0]); });
            row.addView(call);
            row.setOnClickListener(v -> { selectedContact = p[0]; activeTab = 1; render(); });
            body.addView(row, rowLp());
        }
    }

    private void messages() {
        body.addView(label("محادثة مع " + selectedContact, 16, GOLD, true), rowLp());
        bubble("السلام عليكم، واش راك؟", false);
        bubble("لاباس الحمد لله! راني ندور في العاصمة.", true);
        bubble("مليح، نلتقاو في ساحة الشهداء؟", false);
        bubble("على الساعة خمسة إن شاء الله.", true);
        Button reply = button("إرسال: راني جاي، خليلي بلاصة!");
        reply.setOnClickListener(v -> { bubble("راني جاي، خليلي بلاصة!", true); actions.subtitle("📩 وصلت رسالة جديدة من " + selectedContact, "Message sent"); });
        body.addView(reply, rowLp());
        Button back = button("اتصل بـ" + selectedContact);
        back.setOnClickListener(v -> actions.call(selectedContact));
        body.addView(back, rowLp());
    }

    private void calls() {
        body.addView(label("آخر المكالمات", 16, GOLD, true), rowLp());
        String[] entries = {"↙ مراد · اليوم 14:32 · واردة", "↗ ياسين · اليوم 11:05 · صادرة", "↙ خالتي زهرة · أمس 20:14 · فائتة"};
        for (String e : entries) {
            Button b = button(e + "     ☎");
            b.setOnClickListener(v -> actions.call(e.substring(2, e.indexOf('·')).trim()));
            body.addView(b, rowLp());
        }
    }

    private void bubble(String text, boolean outgoing) {
        TextView t = label(text, 14, Color.WHITE, false);
        t.setGravity(Gravity.RIGHT | Gravity.CENTER_VERTICAL);
        t.setPadding(dp(12), dp(9), dp(12), dp(9));
        t.setBackground(round(outgoing ? 0xFF145B4B : 0xFF243648, 14));
        LinearLayout.LayoutParams lp = rowLp(); lp.width = -1;
        body.addView(t, lp);
    }

    private LinearLayout card() {
        LinearLayout row = new LinearLayout(activity);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(12), dp(8), dp(8), dp(8));
        row.setBackground(round(0xFF142433, 12));
        return row;
    }

    private Button button(String text) {
        Button b = new Button(activity);
        b.setText(text); b.setTextColor(Color.WHITE); b.setTextSize(12); b.setAllCaps(false);
        b.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        b.setBackground(round(0xFF214335, 11));
        return b;
    }

    private TextView label(String text, int size, int color, boolean bold) {
        TextView t = new TextView(activity); t.setText(text); t.setTextSize(size); t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        t.setGravity(Gravity.RIGHT | Gravity.CENTER_VERTICAL); return t;
    }

    private LinearLayout.LayoutParams rowLp() {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.setMargins(0, dp(4), 0, dp(4)); return lp;
    }

    private GradientDrawable round(int color, int radius) {
        GradientDrawable d = new GradientDrawable(); d.setColor(color); d.setCornerRadius(dp(radius));
        d.setStroke(dp(1), 0x6643DCA1); return d;
    }

    private int dp(float value) { return (int)(value * activity.getResources().getDisplayMetrics().density + 0.5f); }
}

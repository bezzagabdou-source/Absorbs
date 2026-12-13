package dz.elbahdja.algiers;

import android.content.Context;
import android.content.SharedPreferences;

/** Persistent in-game language selection shared by the Android HUD and menus. */
public final class GameLanguage {
    public static final int ARABIC_DZ = 0;
    public static final int FRENCH = 1;
    public static final int ENGLISH = 2;
    private static final String PREFS = "algiers_game_settings";
    private static final String KEY_LANGUAGE = "ui_language";

    private GameLanguage() {}

    public static int get(Context context) {
        return Math.max(ARABIC_DZ, Math.min(ENGLISH,
                context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                        .getInt(KEY_LANGUAGE, ARABIC_DZ)));
    }

    public static void set(Context context, int language) {
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                .putInt(KEY_LANGUAGE, Math.max(ARABIC_DZ, Math.min(ENGLISH, language)))
                .apply();
    }

    public static String choose(int language, String arabic, String french, String english) {
        if (language == FRENCH) return french;
        if (language == ENGLISH) return english;
        return arabic;
    }
}

# REDER BALL — ProGuard (يحمي جسر JNI من المطامير)
-keep class com.rederball.game.Engine { *; }
-keepclasseswithmembernames class * {
    native <methods>;
}
-keep class com.rederball.game.** { *; }

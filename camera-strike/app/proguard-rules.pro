# Camera Strike — R8 / ProGuard rules.
# minifyEnabled is off for now (M1); these rules become active at M7 polish.

# The JNI bridge is called by name from Java — never rename or strip it.
-keep class com.camerastrike.game.jni.NativeBridge { *; }

# Keep every native method and its host class.
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# Keep line numbers for readable crash reports.
-keepattributes SourceFile,LineNumberTable
-renamesourcefileattribute SourceFile

# =============================================================================
# DZAIR-SHIELD v14.0.0 — R8 Bytecode Hardening & Obfuscation Rules
# Obfuscates internal Java classes/methods/fields while keeping JNI & Activity.
# =============================================================================

# Flatten obfuscated internal classes into compact package namespace
-repackageclasses 'dz.s'
-allowaccessmodification
-optimizationpasses 4

# Keep Activity entrypoint referenced by AndroidManifest.xml
-keep public class dz.elbahdja.algiers.MainActivity extends android.app.Activity

# Keep JNI native bridge class & exact native method names linked to libelbahdja_native.so
-keep class dz.elbahdja.algiers.NativeBridge {
    public static native <methods>;
}

# Keep any native method signatures across all classes
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# Keep GLSurfaceView & standard View constructors (in case instantiated reflectively)
-keep public class * extends android.view.View {
    public <init>(android.content.Context);
    public <init>(android.content.Context, android.util.AttributeSet);
}

# Strip debug/verbose Log calls from release bytecode so reverse engineers get zero trace clues
-assumenosideeffects class android.util.Log {
    public static int v(...);
    public static int d(...);
    public static int i(...);
}

# Scrub source file names & local debug metadata to obscure stack traces
-renamesourcefileattribute Dz
-keepattributes RuntimeVisibleAnnotations,InnerClasses,EnclosingMethod

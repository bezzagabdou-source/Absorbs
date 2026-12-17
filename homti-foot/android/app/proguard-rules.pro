# The VM resolves native methods by name: never rename or strip them.
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# The engine bridge is referenced from JNI in both directions.
-keep class com.homti.foot.EngineBridge { *; }
-keep class com.homti.foot.GameView { *; }

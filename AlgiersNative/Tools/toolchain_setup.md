# Offline toolchain recipe (no apt, no Android Studio)

Everything below was assembled from git mirrors already reachable from the
build sandbox. Total ≈ 1.1 GB unpacked.

## 1. Clang 18 (host compiler, cross-targets aarch64/armv7)

```
git clone --filter=blob:none --depth 1 -b android15-release \
    https://github.com/msft-mirror-aosp/platform.prebuilts.clang.host.linux-x86
# sparse: clang-r522817/bin/, clang-r522817/lib/clang/18/include/,
#         clang-r522817/lib/clang/18/lib/linux/  (+ linux/arm, linux/aarch64)
```

Then **clear `skip-worktree`** for the paths you need, otherwise the sparse
checkout stays empty:

```
git config core.sparseCheckoutCone false
git ls-files -v | awk '$1=="S"{print $2}' | xargs -r git update-index --no-skip-worktree
git checkout-index -f --ignore-skip-worktree-bits -- <path>
```

## 2. NDK r23 sysroot (headers + stub libs + static C++ runtime)

```
git clone --filter=blob:none --depth 1 https://github.com/chromium-full-mirror/android_ndk
# sparse: toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
#         .../sysroot/usr/include/c++/v1
#         .../sysroot/usr/lib/{aarch64-linux-android,arm-linux-androideabi}
```

## 3. `<numbers>` shim — REQUIRED

NDK r23 ships libc++ `_LIBCPP_VERSION 11000`, which has `span`/`concepts` but
**no `<numbers>`**, `<format>`, `<ranges>`, `<source_location>`. The game uses
`std::numbers`. Every C++ translation unit is compiled with:

```
-isystem build/toolchain/compat      # contains a hand-written <numbers>
```

## 4. The compile recipe

```
clang++ --target=aarch64-linux-android24 \
        --sysroot=$NDK/sysroot \
        -resource-dir clang-r522817/lib/clang/18 \
        -isystem build/toolchain/compat \
        -O2 -std=c++20 -fPIC -fvisibility=hidden ...
```

Do **not** use the legacy `build/toolchain/server-sysroot` bionic tree, and do
**not** mix libc++ versions (`-nostdinc++` + an external v1) — both produce
`__RENAME_LDBL` parse errors or `reference to unresolved using declaration`.

## 5. Linking (this is where a real bug hid)

```
clang++ ... -shared -static-libstdc++ -o libelbahdja_native.so *.o \
    -L$SYSROOT/usr/lib/aarch64-linux-android/24 \
    -L$SYSROOT/usr/lib/aarch64-linux-android \
    -L$CLANG/lib/clang/18/lib/linux -L$CLANG/lib/clang/18/lib/linux/aarch64 \
    -lc++_static -lc++abi -landroid -llog -lEGL -lGLESv3 -lm -ldl -lz -lc
```

`-static-libstdc++` is **not optional**: without it the driver appends a
`DT_NEEDED libc++_shared.so` even though the static runtime was linked by hand.
The resulting APK would crash at `dlopen` on any device missing that library.
`Tools/verify_apk.py` check [7] catches exactly this regression.

## 6. Android SDK pieces

```
platform.prebuilts.sdk   -> build-tools aapt2/aapt/zipalign/apksigner/d8 + platforms/34/android.jar
platform.prebuilts.jdk.jdk17 -> java/javac/jar/keytool
```

`d8` in this build-tools wants `--min-sdk-version` (not `--min-api`), and its
worker pool dies on high core counts — run it with
`-XX:ActiveProcessorCount=2`. It also cannot read class files above Java 8 in
this configuration, so `javac --release 8` is used.

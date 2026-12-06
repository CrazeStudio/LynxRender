## LynxRender

LynxRender is an LTW-based OpenGL rendering backend for Mojo Launcher and other launchers that support FCL renderer plugins.

### Build the plugin APK

The `wrapper` Android application module packages the native renderer library (`liblynx.so`) from the `ltw` module and advertises it through the FCL renderer-plugin manifest metadata as **LYNX**. The APK includes a custom LynxRender launcher icon and a Material 3 companion screen; it appears in the Android app launcher as **LynxRender**.

```sh
./gradlew :wrapper:assembleRelease
```

The APK is written to `wrapper/build/outputs/apk/release/wrapper-release.apk`. Install it on the Android device, then select **LYNX** in the renderer settings of an FCL-plugin-compatible launcher. The launcher loads `liblynx.so` from the plugin's native library directory. The app's launcher label remains **LynxRender**.

For a debug build, use `./gradlew :wrapper:assembleDebug`. Release builds currently use the debug signing configuration; configure a private release keystore before distributing a production release.

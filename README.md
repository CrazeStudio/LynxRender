## LynxRender

LynxRender is an LTW-based OpenGL rendering backend for Mojo Launcher and other launchers that support FCL renderer plugins.

### Build the plugin APK

The `wrapper` Android application module packages the native `libltw.so` library from the `ltw` module and advertises it through the FCL renderer-plugin manifest metadata. The APK includes a custom LynxRender launcher icon and a Material 3 companion screen; it appears in the Android app launcher as **LynxRender**.

```sh
./gradlew :wrapper:assembleDebug
```

The APK is written to `wrapper/build/outputs/apk/debug/wrapper-debug.apk`. Install it on the Android device, then select **LynxRender** in the renderer settings of an FCL-plugin-compatible launcher. The APK does not launch Minecraft itself; the launcher loads `libltw.so` from the plugin's native library directory.

For a release APK, use `./gradlew :wrapper:assembleRelease`. This project currently uses the debug signing configuration for release builds; configure a private release keystore before distributing a production release.

# OpenLTW

OpenLTW is created to improve your exprience <a href="https://github.com/CrazeStudio/CrazeLauncher">CrazeLauncher</a>
and others which supports FclPlugin. This is based on LTW launcher

## Sodium and other mods

OpenLTW is a thin OpenGL core to OpenGL ES wrapper, and the extensions that renderer-replacing mods such as Sodium rely on
(multi-draw, base vertex draws, buffer storage, indirect draws) are provided or emulated. Notes:

- Recent Sodium releases (0.6.13, and 0.5.13 on 1.20.1) refuse to start when they detect PojavLauncher. That check is in
  Sodium and the launcher, not in the renderer. The community mod Podium removes it.
- Base vertex ranges are batched into one driver call when the device has `GL_EXT_draw_elements_base_vertex` and
  `GL_EXT_multi_draw_arrays`; otherwise they are emulated with indirect draws on OpenGL ES 3.1+.
- Mods that need extra GL functions or extensions can be supported without patching the renderer through plugins.

## Plugins and configuration

The renderer can load plugins (shared libraries) that override GL functions, add extensions and query the
host's capabilities. It also has an optional on-disk shader cache and several tuning variables.
See [docs/PLUGINS.md](docs/PLUGINS.md) and [docs/example_plugin.c](docs/example_plugin.c).

Release builds are compiled with `-O3` and ThinLTO.

The native library is still named `libltw.so` and the Java package is unchanged, so existing launchers keep working.

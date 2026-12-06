## Large Thin Wrapper

A thin OpenGL core-to-OpenGL ES wrapper, primarily intended for running Minecraft.

# Building

`./gradlew :ltw:assembleRelease`

After completion, an AAR with native libraries will be available in `ltw/build/outputs/aar/ltw-release.aar`

Release builds use `-O3` and ThinLTO.

# Plugins and configuration

LTW can load plugins (shared libraries) that override GL functions, add extensions and query the host's
capabilities. It also has an optional on-disk shader cache and several tuning variables.
See [docs/PLUGINS.md](docs/PLUGINS.md) and [docs/example_plugin.c](docs/example_plugin.c).

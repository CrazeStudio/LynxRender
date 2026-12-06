## LynxRender
LynxRender is created to improve your exprience <a href="https://github.com/CrazeStudio/CrazeLauncher">CrazeLauncher</a>
and others which supports FclPlugin. This is based on LTW launcher

## Plugins and configuration

The renderer can load plugins (shared libraries) that override GL functions, add extensions and query the
host's capabilities. It also has an optional on-disk shader cache and several tuning variables.
See [docs/PLUGINS.md](docs/PLUGINS.md) and [docs/example_plugin.c](docs/example_plugin.c).

Release builds are compiled with `-O3` and ThinLTO.

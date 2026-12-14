# Media Center

## Build dependencies

```
sdl2 yaml-cpp
```

Build and install:

```sh
make
make install
```

The first installation seeds `~/.config/media-center/theme.yml`. Existing user
configuration is never overwritten by `make install`. When `XDG_CONFIG_HOME`
is set, the application uses `$XDG_CONFIG_HOME/media-center/theme.yml` instead.

## Themes

SVG assets are embedded in `src/Texture/TextureTemplates.hpp`; the application
recolors those strings in memory using `theme.yml`.

Change the top-level `current_theme` value in `theme.yml` to select a theme.
The running application checks the configuration file every 100 ms and reloads
the theme automatically.

The application builds the replacement
scene before committing it, so an invalid edit leaves the previous theme visible
and reports the error to stderr.

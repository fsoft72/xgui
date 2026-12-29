# Light / dark mode

**Intent:** xgui applications follow the light or dark preference of the desktop, and can choose a mode themselves.

## Approaches

- **GTK setting plus desktop portal (chosen):** `GtkSettings:gtk-interface-color-scheme` restyles every window at runtime. On X11 GTK does not receive the preference of the desktop, so xgui reads it from the portal.
- Manual light/dark only: simpler, but ignores the desktop.
- Own CSS palettes: full control, but every widget has to be maintained.
- libadwaita: complete, but a new dependency that imposes its style.

## Design

- `Master::SetColorScheme("system" | "light" | "dark")`, `GetColorScheme()` and `IsDarkMode()`. The default is `system`. An unknown value is reported and ignored. The choice is kept when the Master is created again after `Quit()`.
- `system` reads `org.freedesktop.appearance color-scheme` from `org.freedesktop.portal.Settings` and follows its `SettingChanged` signal. Without a portal, or without a preference, GTK decides.
- JSON: `color-scheme` property of the window. It applies to the whole application.
- `xgui-example`: `--light` and `--dark`, which win over the JSON file.
- The GTK backend requires GTK 4.20: no fallback on `gtk-application-prefer-dark-theme`.

## Non-goals

- Win32 and OpenStep: the scheme is stored, the look does not change.
- Colors of List and Tree styles stay as the application sets them.
- Custom themes, and an event for scheme changes.

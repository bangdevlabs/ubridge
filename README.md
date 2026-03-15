# ubridge — Unit Converter

ubridge is a graphical unit converter built with SDL3 and Clay UI.
Type a number, pick the units and get instant results.

---

## Supported Conversions

| Category    | Units                              |
|-------------|------------------------------------|
| Temperature | Celsius (C), Fahrenheit (F)        |
| Distance    | Meter (m), Feet (ft), Inch (in), Centimeter (cm) |

---

## Controls

| Key         | Action                            |
|-------------|-----------------------------------|
| `0-9` / `.` | Type a value                     |
| `-`         | Negative sign (at start)          |
| `Backspace` | Delete last character             |
| `Space`     | Clear input                       |
| `Tab`       | Swap from/to units                |
| `Left`      | Cycle source unit                 |
| `Right`     | Cycle target unit                 |
| `Up / Down` | Change category                   |
| `Enter`     | Save result to history            |
| `P`         | Export history as PDF             |

---

## Dependencies

- `SDL3`
- `SDL3_ttf`
- `SDL3_image`

On macOS with Homebrew:

```sh
brew install sdl3 sdl3_ttf sdl3_image
```

---

## Build & Run

```sh
cc nob.c -o nob
./nob build
./nob run
```

---

## Project Layout

```
ubridge/
├── main.c                              # SDL3 app loop and input handling
├── nob.c                               # Single-file build system
├── nob.h                               # nob header
├── clay.h                              # Clay immediate-mode UI library
├── src/
│   ├── conv.c / conv.h                 # Conversion formulas
│   ├── temp.c                          # Temperature conversion router
│   ├── distance.c                      # Distance conversion router
│   └── ubridge.c                       # CLI entry point (standalone)
├── examples/
│   └── shared-layouts/
│      └── carbonite_template.c         # Clay UI layout (sidebar + converter)
├── renderers/
│   └── SDL3/
│      └── clay_renderer_SDL3.c         # Clay -> SDL3 renderer bridge
└── resources/
    ├── Roboto-Regular.ttf              # UI font
    └── sample.png                      # Sample image asset
```

# Shinobi touchscreen layout

The runtime uses the Shinobi default layout when `touch_layout` is absent from
`config.txt`. The layout can also be overridden by a validated serialized
value in that file. The launcher includes a visual editor for this layout.

## Format

One line in the game's `config.txt`:

```
touch_layout=x,y,r,button,word,label,alpha;x,y,r,button,word,label,alpha;...
```

- `x`, `y`: centre, normalized to the landscape screen (0.0–1.0).
- `r`: circle radius as a fraction of screen height (0.025–0.18).
- `button`: Nintendo Switch button bit (decimal or `0x` hexadecimal).\n- `word`: reserved action metadata (0–255); not interpreted by the runtime yet.
- `word`: reserved action metadata (0–255); not interpreted by the runtime yet.
- `label`: glyph code (0–255); the visible glyph is independent of the button bit.
- `alpha`: idle opacity (0.05–0.34). Pressed buttons brighten automatically. Six-field entries remain valid and default to 0.20. Numeric fields are parsed as decimal unless explicitly prefixed with `0x`.

The launcher now exposes **Editar controles**: drag a button in the preview, select it to change its size and idle transparency, restore the defaults, or save. Saving writes the seven-field value into the selected game folder's `config.txt`.

The parser accepts at most 32 controls, rejects duplicate button bits, invalid
coordinates/radii, missing fields and malformed values. If the complete value
is invalid, the runtime ignores it and uses the built-in Shinobi layout.

## Shinobi button and label values

| Control | Button bit | Glyph |
|---|---:|---:|
| A | 1 | 1 |
| B | 2 | 2 |
| X | 4 | 3 |
| Y | 8 | 4 |
| L | 64 | 5 |
| R | 128 | 6 |
| ZL | 256 | 87 |
| ZR | 512 | 103 |
| + | 1024 | 8 |
| − | 2048 | 9 |

ZL and ZR are separate native inputs and separate hit targets. Do not reuse a
button bit for both controls.

The default positions are defined in `runtime/src/touch_layout.cpp`. The
left half of the screen remains the relative virtual stick; the layout controls
are placed on the right and along the top edge.

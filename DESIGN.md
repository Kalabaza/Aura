---
name: Aura
description: One weather display, five styles. Settings > Look switches between them.
styles: [Sky, Almanac, Gauge, Pixel town, Hills]
---

# Design System: Aura

## Idea

Aura sits in the corner of someone's eye all day, so the owner picks how it looks. The five styles
show the same facts and share one set of controls and gestures; only the drawing differs. A style is
one row of `STYLES[]` in `aura.ino` plus one `draw_*()` function.

| Style | Idea | Font |
|---|---|---|
| Sky (default) | A blend that follows the weather, soft icons, forecast on a glass panel | Figtree |
| Almanac | Ink on paper: outlines, thin rules, red only for a bolt and for rain of 50% or more | Source Serif 4 |
| Gauge | A dial: today's low to high as an arc, now as a marker; the forecast as bars | Saira Semi Condensed |
| Pixel town | A little house in the current weather, on a grid of 4 pixels | Jersey 10 |
| Hills | The front hill follows the forecast temperatures | Outfit |

## Color

- Each style has a day and a dark set of seven control colors (`Colors`). Dark is used when it is
  night outside or night mode is on.
- Scenes are lit by `mood()`: fair, grey, storm or night.
- The panel has 16-bit color. Dark greys need red and blue equal and green twice as large in
  5-6-5 steps, or they turn green.
- Red buttons appear once: the one that really resets the Wi-Fi.

## Icons

`shape_icon()` draws every weather icon from discs, lines and triangles on a 32 x 32 grid, at any
size, filled or as outlines. Pixel town uses 10-cell sprites instead. Shape carries the meaning, so
an icon must be recognizable without its color. The moon's crescent is cut out with `backdrop`, so
set that before drawing an icon.

## Type

Text is placed on baselines. Body fonts carry Latin-1 plus the interface's own characters; the big
temperature fonts carry digits only. Jersey 10 is scaled so that its grid lands on whole pixels.

## Layout

- Above `split`: tap for settings. Below it: the forecast; a tap switches hourly and daily.
  `draw_marker()` heads it in every style with the name of the view and two dots.
- Notes (hints, "No Wi-Fi") are a label over the forecast. Old data replaces "Feels like" with its
  age.
- Settings: a home list of five 53px rows, each with its current values in `dim`, and one page per
  row. A choice is a group of buttons with the current one filled. Every style uses the same
  positions.

## Rules

- State is shape before color: offline is flat bars with a slash.
- No bitmaps, and no animation on the main screen.
- A new style must read in all seven languages, in Fahrenheit, at night, offline and without data.

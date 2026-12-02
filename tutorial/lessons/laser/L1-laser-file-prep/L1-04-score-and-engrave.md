---
id: L1-04-score-and-engrave
title: Score and engrave
module: L1
minutes: 8
requires: [L1-03-cut-lines-are-strokes]
unlocks: {}
setup: {open: media/L1-04-start.svg}
---
Three jobs, three looks: **cut** goes right through, **score** is a light line on the surface, **engrave** fills a shape with burn.

## Step: score-line
Make the line called "fold" a thin {{score.stroke_name}} stroke, so it scores rather than cuts.

- Hint: Same dialog as last time.
- Hint: Only the stroke colour changes.
- Demo: select fold; set fold stroke {{score.stroke}}

```check
object: {id: fold, stroke: "{{score.stroke}}", stroke_width_mm: {max: "{{score.max_width_mm}}"}}
```

## Step: engrave-fill
Make the star solid black with no outline, so it engraves.

- Hint: Fill tab: flat colour, black.
- Hint: Stroke paint tab: click the X for none.
- Demo: select star; set star fill {{engrave.fill}}; set star stroke none

```check
object: {id: star, fill: "{{engrave.fill}}", stroke: none}
```

## Step: no-mixing
A shape must not be both a cut and an engrave. Check the circle only has a stroke.

- Hint: If it has a fill, remove it.
- Hint: Open Fill and Stroke and click the X on the Fill tab.
- Demo: select hole; set hole fill none

```check
object: {id: hole, fill: none}
```

## Step: order
Rename the layers so the running order is engrave, then score, then cut.

- Hint: Double-click a layer name to rename it.
- Hint: Cut goes last so parts do not drop out before the other jobs run.
- Demo: dialog layers

```check
layer: {names_in_order: ["1-engrave", "2-score", "3-cut"]}
```

## Recap
Colour tells the laser what to do. Layer order is the running order.

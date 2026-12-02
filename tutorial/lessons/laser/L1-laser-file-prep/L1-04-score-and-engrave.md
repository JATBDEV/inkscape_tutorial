---
id: L1-04-score-and-engrave
title: Score and engrave
module: L1
minutes: 8
requires: [L1-03-cut-lines-are-strokes]
unlocks: {tools: [layers]}   # the layer-order step needs Layers and Objects
setup: {open: media/L1-04-start.svg}
---
Three jobs, three looks: **cut** goes right through, **score** is a light line on the surface, **engrave** fills a shape with burn.

## Step: score-line
Turn the "fold" line into a score line: {{score.stroke_name}} and thin.
The fold line is the short straight black line on the left, below the small circle.
1. Click exactly on the line to select it (the status bar says "Path 2 nodes").
2. Hold Shift and click the blue Score swatch in the colour strip at the bottom.
3. Its width is already thin enough. If not, set it to {{score.max_width_mm}} mm on the Stroke style tab of Fill and Stroke.

- Hint: Shift+click a swatch sets the outline; a plain click sets the fill.
- Hint: Hover the swatches to see which is Score.
- Demo: select fold; set fold stroke {{score.stroke}}
- Solve: select fold; css fold stroke {{score.stroke}}; css fold stroke-width {{score.max_width_mm}}

```check
object: {id: fold, stroke: "{{score.stroke}}", stroke_width_mm: {max: "{{score.max_width_mm}}"}}
```

## Step: engrave-fill
Make the star solid black with no outline, so it engraves.
1. Click the star.
2. Click the black Engrave swatch in the colour strip. That sets the fill.
3. Hold Shift and click the X at the far left of the strip. That removes the outline.

- Hint: Plain click on the black Engrave swatch sets the fill.
- Hint: Shift+click the X removes the outline.
- Demo: select star; set star fill {{engrave.fill}}; set star stroke none
- Solve: select star; css star fill {{engrave.fill}}; css star stroke none

```check
object: {id: star, fill: "{{engrave.fill}}", stroke: none}
```

## Step: no-mixing
Take the fill off the small circle.
A shape that is filled and outlined would be cut and engraved, so the circle keeps only its outline.
1. Click the small black circle.
2. Click the X at the far left of the colour strip.

- Hint: If it has a fill, remove it.
- Hint: A plain click on the X removes the fill.
- Demo: select hole; set hole fill none
- Solve: select hole; css hole fill none

```check
object: {id: hole, fill: none}
```

## Step: order
Make three layers called 1-engrave, 2-score and 3-cut.
The laser runs layers in order, so engrave goes first and cut goes last.
1. Click the Layer menu at the top, then Add Layer.
2. Type 1-engrave as the name and click Add.
3. Do the same for 2-score, then 3-cut. The spelling and the dash matter.

- Hint: Double-click a layer name to rename it.
- Hint: Cut goes last so parts do not drop out before the other jobs run.
- Demo: dialog layers
- Solve: dialog layers; expect-dialog layers; layer 1-engrave; layer 2-score; layer 3-cut

```check
layer: {names_in_order: ["1-engrave", "2-score", "3-cut"]}
```

## Recap
Colour tells the laser what to do. Layer order is the running order.

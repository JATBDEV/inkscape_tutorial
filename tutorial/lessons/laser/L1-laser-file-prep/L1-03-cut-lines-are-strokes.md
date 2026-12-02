---
id: L1-03-cut-lines-are-strokes
title: Cut lines are strokes
module: L1
minutes: 8
requires: [L1-02-exact-size]
unlocks: {tools: [fill-and-stroke]}
setup: {open: media/L1-03-start.svg}
---
On the {{name}}, the laser decides what to do by **colour and line thickness**. A thin {{cut.stroke_name}} line with no fill means *cut right through*.

## Step: pick-square
Select the grey square.
1. Click the select tool (the arrow).
2. Click on the grey square. Arrows appear around it when it is selected.

- Hint: Use the arrow tool.
- Hint: Click on the edge of the square.
- Demo: tool select; select sq
- Solve: tool select; select sq

```check
selected: {id: sq}
```

## Step: no-fill
Remove the grey fill from the square.
1. Keep the square selected.
2. In the colour strip at the bottom of the window, click the X at the far left. Clicking sets the fill, and X means none.

- Hint: The colour strip is the row of swatches along the bottom of the window.
- Hint: The X means no paint. A plain click sets the fill.
- Demo: select sq; dialog fill-and-stroke; set sq fill none
- Solve: dialog fill-and-stroke; expect-dialog fill-and-stroke; css sq fill none

```check
object: {id: sq, fill: none}
```

## Step: stroke-colour
Make the square's outline the Cut colour, {{cut.stroke_name}}.
1. Keep the square selected.
2. Hold Shift and click the red Cut swatch in the colour strip at the bottom. Shift+click sets the outline.
It must be exactly this red ({{cut.stroke}}): the laser reads it as "cut". Hover a swatch to see its name.

- Hint: Shift+click, not a plain click: a plain click would fill the square red.
- Demo: set sq stroke {{cut.stroke}}
- Solve: css sq stroke {{cut.stroke}}

```check
object: {id: sq, stroke: "{{cut.stroke}}"}
```

## Step: stroke-width
Make the outline {{cut.max_width_mm}} mm thick or thinner.
1. Press Shift+Ctrl+F to open Fill and Stroke and click the Stroke style tab.
2. Set the unit next to Width to mm.
3. Type {{cut.max_width_mm}} in Width and press Tab.

- Hint: Check the unit says mm.
- Hint: Type the number, then press Tab.
- Demo: select sq; set sq stroke-width {{cut.max_width_mm}}
- Solve: css sq stroke-width {{cut.max_width_mm}}

```check
object: {id: sq, stroke_width_mm: {max: "{{cut.max_width_mm}}"}}
```

## Recap
Cut = no fill, thin {{cut.stroke_name}} line. You will see this rule again.

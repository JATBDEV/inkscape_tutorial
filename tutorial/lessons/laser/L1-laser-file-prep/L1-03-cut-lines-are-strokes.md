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
Click the square so it is selected.

- Hint: Use the arrow tool.
- Hint: Click on the edge of the square.
- Demo: tool select; select sq

```check
selected: {id: sq}
```

## Step: no-fill
Open Fill and Stroke. On the Fill tab click the X to remove the fill.

- Hint: Shift+Ctrl+F opens the dialog.
- Hint: The X means no paint.
- Demo: select sq; dialog fill-and-stroke; set sq fill none

```check
object: {id: sq, fill: none}
```

## Step: stroke-colour
On the Stroke paint tab choose flat colour and set it to {{cut.stroke}}.

- Hint: Type the code into the RGBA box, then press Enter.
- Demo: set sq stroke {{cut.stroke}}

```check
object: {id: sq, stroke: "{{cut.stroke}}"}
```

## Step: stroke-width
On the Stroke style tab set the width to {{cut.max_width_mm}} mm or less.

- Hint: Check the unit says mm.
- Hint: Type the number, then press Tab.
- Demo: select sq; set sq stroke-width {{cut.max_width_mm}}

```check
object: {id: sq, stroke_width_mm: {max: "{{cut.max_width_mm}}"}}
```

## Recap
Cut = no fill, thin {{cut.stroke_name}} line. You will see this rule again.

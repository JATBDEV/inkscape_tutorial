---
id: L1-02-exact-size
title: Make things the exact size
module: L1
minutes: 8
requires: [L1-01-set-up-document]
unlocks: {tools: [rect, ellipse, select, transform-dialog]}
---
Eyeballing a size on screen is not good enough. We will make a 60 mm square and a 6 mm hole with exact numbers.

## Step: draw-rect
Draw a rectangle.
1. Click the rectangle tool (the square icon on the left), or press R.
2. Drag on the page to draw any rectangle.

- Hint: The rectangle tool is the square icon.
- Hint: Press R on the keyboard.
- Demo: tool rect
- Solve: tool rect; add rect id=r1 x=10 y=10 width=30 height=20 style=fill:#cccccc

```check
count: {type: rect, min: 1}
```

## Step: set-size
Make the rectangle exactly 60 mm square.
1. Click the select tool (the arrow at the top of the tool bar), then click your rectangle.
2. In the bar above the page, check the unit box says mm.
3. Type 60 in W, press Tab, type 60 in H, then press Enter.

- Hint: Click the rectangle with the select tool first.
- Hint: Type 60 in W, press Tab, type 60 in H, press Enter.
- Demo: tool select
- Solve: tool select; attr r1 width 60; attr r1 height 60

```check
object: {type: rect, width_mm: {equals: 60, tol: 0.1}, height_mm: {equals: 60, tol: 0.1}}
```

## Step: circle
Make a circle exactly 6 mm across.
1. Click the ellipse tool (the circle icon), or press E, and drag a small circle.
2. Switch to the select tool, then type 6 in W and 6 in H and press Enter.

- Hint: Use the ellipse tool (press E).
- Hint: Same W and H boxes as before.
- Demo: tool ellipse
- Solve: add circle id=c6 cx=120 cy=40 r=3 style=fill:#cccccc

```check
object: {type: ellipse, width_mm: {equals: 6, tol: 0.1}, height_mm: {equals: 6, tol: 0.1}}
```

## Recap
Sizes and positions come from numbers, not guesswork.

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
Pick the rectangle tool and drag out any rectangle on the page.

- Hint: The rectangle tool is the square icon.
- Hint: Press R on the keyboard.
- Demo: tool rect

```check
count: {type: rect, min: 1}
```

## Step: set-size
Switch to the select tool. In the top bar set W and H to 60 mm each.

- Hint: Click the rectangle with the select tool first.
- Hint: Type 60 in W, press Tab, type 60 in H, press Enter.
- Demo: tool select

```check
object: {type: rect, width_mm: {equals: 60, tol: 0.1}, height_mm: {equals: 60, tol: 0.1}}
```

## Step: circle
Draw a circle, then make it exactly 6 mm wide and 6 mm high.

- Hint: Use the ellipse tool (press E).
- Hint: Same W and H boxes as before.
- Demo: tool ellipse

```check
object: {type: ellipse, width_mm: {equals: 6, tol: 0.1}, height_mm: {equals: 6, tol: 0.1}}
```

## Recap
Sizes and positions come from numbers, not guesswork.

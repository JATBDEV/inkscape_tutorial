---
id: L1-08-fit-kerf-and-offset
title: Make it fit (kerf)
module: L1
minutes: 10
requires: [L1-07-overlaps-and-combine]
unlocks: {commands: [outset, inset, dynamic-offset]}
setup: {open: media/L1-08-slot.svg}
---
The laser burns away a thin strip of material called the kerf, about {{kerf_mm}} mm on the {{name}}. A slot cut to exactly 3 mm comes out slightly wide, so we shrink slots and grow tabs a little. Test on scrap first. (Numbers are placeholders until staff confirm them.)

## Step: read
Your slot is drawn 3 mm wide and your material is 3 mm thick. After the cut the slot will be a bit too loose. Read that, then press Next.

- Hint: Nothing to do here.
- Hint: Press Next when you are ready.

```check
auto: true
```

## Step: shrink-slot
Select the slot and shrink it with Path, Inset until it is {{fit.slot_mm}} mm wide.

- Hint: Ctrl and ( shrinks the shape.
- Hint: If it got too small, undo and set the step amount in Preferences, Steps.
- Demo: tool select; select slot

```check
object: {id: slot, width_mm: {equals: "{{fit.slot_mm}}", tol: 0.03}}
```

## Step: grow-tab
Do the opposite for the tab on the second part: grow it with Outset until it is {{fit.tab_mm}} mm wide.

- Hint: Ctrl and ) grows the shape.
- Hint: Check the width in the top bar after each step.
- Demo: tool select; select tab

```check
object: {id: tab, width_mm: {equals: "{{fit.tab_mm}}", tol: 0.03}}
```

## Recap
Holes get smaller on the drawing, outer parts get bigger. Always test with scrap.

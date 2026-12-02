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
Kerf: the laser burns away a thin strip.
Your slot is drawn 3 mm wide for 3 mm material. After cutting it will be a bit loose, so next you'll shrink it. Press Continue when ready.

- Hint: Nothing to do here.
- Hint: Press Next when you are ready.
- Solve: select slot

```check
auto: true
```

## Step: shrink-slot
Shrink the slot to {{fit.slot_mm}} mm wide.
1. Click the slot with the select tool.
2. Open the Path menu and click Inset (Ctrl and ( ). Repeat until W shows {{fit.slot_mm}}.
3. If it goes too small, press Ctrl+Z.

- Hint: Ctrl and ( shrinks the shape.
- Hint: If it got too small, undo and set the step amount in Preferences, Steps.
- Demo: tool select; select slot
- Solve: select slot; attr slot width {{fit.slot_mm}}

```check
object: {id: slot, width_mm: {equals: "{{fit.slot_mm}}", tol: 0.03}}
```

## Step: grow-tab
Grow the tab to {{fit.tab_mm}} mm wide.
1. Click the tab with the select tool.
2. Open the Path menu and click Outset (Ctrl and ) ). Repeat until W shows {{fit.tab_mm}}.

- Hint: Ctrl and ) grows the shape.
- Hint: Check the width in the top bar after each step.
- Demo: tool select; select tab
- Solve: select tab; attr tab width {{fit.tab_mm}}

```check
object: {id: tab, width_mm: {equals: "{{fit.tab_mm}}", tol: 0.03}}
```

## Recap
Holes get smaller on the drawing, outer parts get bigger. Always test with scrap.

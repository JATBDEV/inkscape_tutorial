---
id: L1-01-set-up-document
title: Set up the document
module: L1
minutes: 5
requires: []
unlocks: {tools: [document-properties]}
setup: {open: media/L1-01-start.svg}
---
The {{name}} works in real millimetres. This page is set up in pixels and the wrong size, like many files you download, so everything would come out the wrong size when cut. We fix that first.

## Step: open-doc-props
Open Document Properties.
1. Click the File menu at the top left.
2. Click Document Properties near the bottom. A panel opens.

- Hint: It is near the bottom of the File menu.
- Hint: Press Shift+Ctrl+D.
- Demo: dialog document-properties
- Solve: dialog document-properties; expect-dialog document-properties

```check
dialog_open: document-properties
```

## Step: set-units
Set the units to millimetres.
1. In Document Properties, find the box marked Display units.
2. Pick mm from the list.

- Hint: Look for a box labelled Units.
- Hint: Choose mm from the list.
- Demo: dialog document-properties
- Solve: doc-units mm

```check
doc: {units: mm}
```

## Step: set-size
Make the page {{bed_mm[0]}} mm wide and {{bed_mm[1]}} mm high, the size of the laser bed.
1. In Document Properties, check the unit next to Width says mm.
2. Type {{bed_mm[0]}} in Width and press Tab.
3. Type {{bed_mm[1]}} in Height and press Enter.

- Hint: Type the numbers in the Width and Height boxes.
- Hint: Width first, then height.
- Demo: dialog document-properties
- Solve: doc-size {{bed_mm[0]}} {{bed_mm[1]}} mm

```check
doc: {width_mm: {equals: "{{bed_mm[0]}}", tol: 0.5}, height_mm: {equals: "{{bed_mm[1]}}", tol: 0.5}}
```

## Recap
Your page now matches the bed. Anything outside the page will not be cut.

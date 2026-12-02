---
id: L1-01-set-up-document
title: Set up the document
module: L1
minutes: 5
requires: []
unlocks: {tools: [document-properties]}
---
The {{name}} works in real millimetres. If your page is in pixels or the wrong size, everything will be the wrong size when it is cut. We fix that first.

## Step: open-doc-props
Open Document Properties from the File menu.

- Hint: It is near the bottom of the File menu.
- Hint: Press Shift+Ctrl+D.
- Demo: dialog document-properties

```check
dialog_open: document-properties
```

## Step: set-units
Set the display units and page units to mm.

- Hint: Look for a box labelled Units.
- Hint: Choose mm from the list.
- Demo: dialog document-properties

```check
doc: {units: mm}
```

## Step: set-size
Set the page to {{bed_mm[0]}} wide by {{bed_mm[1]}} high. This is the size of the laser bed.

- Hint: Type the numbers in the Width and Height boxes.
- Hint: Width first, then height.
- Demo: dialog document-properties

```check
doc: {width_mm: {equals: "{{bed_mm[0]}}", tol: 0.5}, height_mm: {equals: "{{bed_mm[1]}}", tol: 0.5}}
```

## Recap
Your page now matches the bed. Anything outside the page will not be cut.

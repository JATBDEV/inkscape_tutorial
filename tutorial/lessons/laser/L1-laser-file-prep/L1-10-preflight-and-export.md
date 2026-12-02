---
id: L1-10-preflight-and-export
title: Pre-flight and export
module: L1
minutes: 15
requires: [L1-09-tidy-up]
unlocks: {tools: [export]}
---
Make a 60 mm keyring: a square with a 6 mm hole, your name engraved and a score line border. Then run the pre-flight check. This is the final challenge, so hints are limited to pointing at the lesson that explains each fault.

## Step: build
Build a 60 mm keyring that passes every check.
A 60 mm square, a 6 mm hole, your name engraved, a score line border, page {{bed_mm[0]}} x {{bed_mm[1]}} mm.
1. Cut lines use the red Cut swatch ({{cut.stroke}}), Shift+click in the colour strip.
2. Layers are named 1-engrave, 2-score and 3-cut.
3. The checklist shows what is still missing.

- Hint: Look at the red crosses in the checklist. Each links to the lesson that explains it.
- Hint: Work through the crosses from top to bottom.
- Solve: doc-units mm; doc-size {{bed_mm[0]}} {{bed_mm[1]}} mm; layer 1-engrave; layer 2-score; layer 3-cut; add rect id=body x=300 y=100 width=60 height=60 style=fill:none;stroke:{{cut.stroke}};stroke-width:0.1; add circle id=keyhole cx=310 cy=110 r=3 style=fill:none;stroke:{{cut.stroke}};stroke-width:0.1

```check
all:
  - doc: {units: mm, width_mm: {equals: "{{bed_mm[0]}}", tol: 0.5}}
  - object: {role: body, width_mm: {equals: 60, tol: 0.2}}
  - object: {role: hole, width_mm: {equals: 6, tol: 0.2}}
  - "no": {type: text}
  - count: {stroke: "{{cut.stroke}}", closed: false, equals: 0}
  - all_objects: {inside_page: true, visible: true, unique_geometry: true}
  - "no": {overlapping_cut_paths: true}
  - layer: {names_in_order: ["1-engrave", "2-score", "3-cut"]}
```

## Step: export
Save a copy as {{export.format}} in a folder called Laser.
1. Open the File menu and click Save a Copy (Shift+Ctrl+Alt+S).
2. Make or open a folder called Laser, pick {{export.format}} as the type and click Save.

- Hint: Shift+Ctrl+Alt+S saves a copy.
- Hint: Pick {{export.format}} in the file type list.
- Solve: saved C:/Users/learner/Laser/keyring.svg

```check
exported: {format: "{{export.format}}", path_pattern: "*/Laser/*"}
```

## Recap
Passed! Show your screen to a member of staff for sign-off. They enter the sign-off PIN.

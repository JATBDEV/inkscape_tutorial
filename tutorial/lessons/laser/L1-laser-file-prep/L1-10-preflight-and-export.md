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
Build the keyring using everything you have learned. The checklist on the right shows what is missing.

- Hint: Look at the red crosses in the checklist. Each links to the lesson that explains it.
- Hint: Work through the crosses from top to bottom.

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
Choose File, Save a Copy and save as {{export.format}} into the Laser folder.

- Hint: Shift+Ctrl+Alt+S saves a copy.
- Hint: Pick {{export.format}} in the file type list.

```check
exported: {format: "{{export.format}}", path_pattern: "*/Laser/*"}
```

## Recap
Passed! Show your screen to a member of staff for sign-off. They enter the sign-off PIN.

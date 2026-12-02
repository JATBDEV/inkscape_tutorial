---
id: L1-09-tidy-up
title: Tidy up before you send it
module: L1
minutes: 8
requires: [L1-08-fit-kerf-and-offset]
unlocks: {tools: [layers], commands: [select-all-in-all-layers]}
setup: {open: media/L1-09-messy.svg}
---
Stray dots, hidden objects and things sitting off the page all still get cut. Clean them out.

## Step: select-all
Select everything in every layer.
1. Open the Edit menu and click Select All in All Layers (Ctrl+Alt+A).
2. Read how many objects the status bar at the bottom says are selected.

- Hint: Ctrl+Alt+A.
- Hint: Look at the status bar.
- Solve: action win.select-all-layers

```check
command_used: select-all-in-all-layers
```

## Step: off-page
Delete the object outside the page.
1. Press 4 to zoom out and see everything.
2. Click the square to the right of the page and press Delete.

- Hint: Press 4 to see everything, 5 to fit the page.
- Hint: Drag a box around the outside objects and press Delete.
- Demo: tool select; select offpage
- Solve: delete offpage

```check
all_objects: {inside_page: true}
```

## Step: hidden
Show and unlock every layer.
1. Open Layers and Objects (Shift+Ctrl+L).
2. It opens below the Tutorial panel. Click each closed eye to show its layer and each padlock to unlock it.

- Hint: Eye icon means visible, padlock means locked.
- Hint: Click each to switch it.
- Demo: dialog layers
- Solve: dialog layers; expect-dialog layers; css layer2 display inline

```check
all_objects: {visible: true, locked: false}
```

## Step: tiny
Delete the two tiny dots near the bottom right.
1. Zoom in on the bottom right of the page.
2. Drag a box around the dots and press Delete.

- Hint: Zoom in on the bottom right.
- Hint: Edit, Select Same, Stroke Colour can help.
- Demo: tool select; select dot1
- Solve: delete dot1; delete dot2

```check
all_objects: {min_size_mm: 0.5}
```

## Step: names
Name the layers 1-engrave, 2-score and 3-cut.
1. In Layers and Objects, double-click a layer name to rename it.
2. You need three layers. Add one with Layer, Add Layer.

- Hint: Double-click a layer name.
- Hint: Engrave first, cut last.
- Demo: dialog layers
- Solve: layer 1-engrave; layer 2-score; layer 3-cut

```check
layer: {names_in_order: ["1-engrave", "2-score", "3-cut"]}
```

## Recap
A tidy file is a safe file.

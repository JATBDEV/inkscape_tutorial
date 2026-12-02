---
id: L1-07-overlaps-and-combine
title: Remove overlaps
module: L1
minutes: 10
requires: [L1-06-closed-paths]
unlocks: {commands: [union, difference, combine]}
setup: {open: media/L1-07-overlap.svg}
---
If two cut shapes overlap, the laser cuts the overlap twice. That burns the material and can start a fire. Merge them into one shape first.

## Step: select-both
Select the two big overlapping circles.
1. Click the select tool, then click one circle.
2. Hold Shift and click the other circle.

- Hint: Click one, hold Shift, click the other.
- Hint: Or drag a box around both.
- Demo: tool select; select c1
- Solve: tool select; select c1 c2

```check
selected: {count: 2, type: ellipse}
```

## Step: union
Merge the two big circles into one shape.
With both selected, open the Path menu and click Union (Ctrl and +).

- Hint: Ctrl and + is the shortcut.
- Hint: The result is one outline, not two.
- Solve: action app.path-union

```check
all:
  - count: {type: ellipse, equals: 1}
  - count: {type: path, equals: 1}
```

## Step: hole
Cut the small circle out of the square.
1. Click the small circle, then hold Shift and click the square around it.
2. Open the Path menu and click Difference (Ctrl and -).

- Hint: Difference removes the top shape from the bottom one.
- Hint: If the wrong thing disappeared, undo and swap the order with Page Up or Page Down.
- Solve: select small; action app.selection-top; select small big; action app.path-difference

```check
path: {subpaths: 2}
```

## Step: duplicates
Delete the hidden copy of the square on the right.
1. Click the square on the right and drag it aside. There is a second one underneath.
2. Click the one you moved and press Delete.

- Hint: Drag one aside to see if there is another underneath.
- Hint: The status bar tells you how many objects are selected.
- Demo: tool select; select dup2
- Solve: delete dup2

```check
all_objects: {unique_geometry: true}
```

## Recap
One line, cut once. No overlaps and no duplicates.

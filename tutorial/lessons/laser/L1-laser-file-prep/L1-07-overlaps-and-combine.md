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
Select both circles.

- Hint: Click one, hold Shift, click the other.
- Hint: Or drag a box around both.
- Demo: tool select; select c1

```check
selected: {count: 2, type: ellipse}
```

## Step: union
Use Path, Union to make one shape.

- Hint: Ctrl and + is the shortcut.
- Hint: The result is one outline, not two.

```check
all:
  - count: {type: ellipse, equals: 1}
  - count: {type: path, equals: 1}
```

## Step: hole
Now cut a hole. Select the small circle and the big shape, with the small circle on top, then Path, Difference.

- Hint: Difference removes the top shape from the bottom one.
- Hint: If the wrong thing disappeared, undo and swap the order with Page Up or Page Down.

```check
path: {subpaths: 2}
```

## Step: duplicates
Sometimes two copies sit exactly on top of each other. Use Edit, Select All and watch the count at the bottom. Delete any extra copy.

- Hint: Drag one aside to see if there is another underneath.
- Hint: The status bar tells you how many objects are selected.
- Demo: tool select; select dup2

```check
all_objects: {unique_geometry: true}
```

## Recap
One line, cut once. No overlaps and no duplicates.

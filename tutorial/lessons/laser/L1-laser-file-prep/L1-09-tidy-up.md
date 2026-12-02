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
Choose Edit, Select All in All Layers and read the object count at the bottom of the window.

- Hint: Ctrl+Alt+A.
- Hint: Look at the status bar.

```check
command_used: select-all-in-all-layers
```

## Step: off-page
Zoom out and delete anything outside the page.

- Hint: Press 4 to see everything, 5 to fit the page.
- Hint: Drag a box around the outside objects and press Delete.
- Demo: tool select; select offpage

```check
all_objects: {inside_page: true}
```

## Step: hidden
Open the Layers panel, unlock and show every layer, then delete anything hidden you do not need.

- Hint: Eye icon means visible, padlock means locked.
- Hint: Click each to switch it.
- Demo: dialog layers

```check
all_objects: {visible: true, locked: false}
```

## Step: tiny
There are tiny dots under 0.5 mm. Find and delete them.

- Hint: Zoom in on the bottom right.
- Hint: Edit, Select Same, Stroke Colour can help.
- Demo: tool select; select dot1

```check
all_objects: {min_size_mm: 0.5}
```

## Step: names
Name each layer after its job: 1-engrave, 2-score, 3-cut.

- Hint: Double-click a layer name.
- Hint: Engrave first, cut last.
- Demo: dialog layers

```check
layer: {names_in_order: ["1-engrave", "2-score", "3-cut"]}
```

## Recap
A tidy file is a safe file.

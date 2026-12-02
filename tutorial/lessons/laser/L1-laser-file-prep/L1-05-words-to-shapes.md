---
id: L1-05-words-to-shapes
title: Turn words into shapes
module: L1
minutes: 6
requires: [L1-04-score-and-engrave]
unlocks: {tools: [text], commands: [object-to-path]}
---
The laser computer may not have your font. Turning text into shapes locks it in, so it cuts or engraves exactly as you see it.

## Step: type
Use the text tool and type your name.

- Hint: The text tool is the big letter A.
- Hint: Click on the page, then type.
- Demo: tool text

```check
count: {type: text, min: 1}
```

## Step: pick-font
Choose a thick, simple font. Thin fonts break when cut.

- Hint: Look for Bold in the style list.
- Hint: Chunky fonts survive best.

```check
object: {type: text, font_weight: {min: 600}}
```

## Step: to-path
Select the text, then choose Path, Object to Path.

- Hint: Shift+Ctrl+C is the shortcut.
- Hint: The text should not be editable afterwards.

```check
all:
  - "no": {type: text}
  - count: {type: path, min: 1}
```

## Step: engrave-it
Make it an engrave: black fill, no stroke.

- Hint: Fill tab: flat colour, black.
- Hint: Stroke paint tab: click the X.

```check
object: {type: path, fill: "{{engrave.fill}}", stroke: none}
```

## Recap
Always convert text last. Keep a copy of the file first in case you need to change the words.

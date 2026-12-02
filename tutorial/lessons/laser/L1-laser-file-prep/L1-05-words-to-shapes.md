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
Type your name on the page.
1. Click the text tool (the A icon), or press T.
2. Click on the page and type your name.

- Hint: The text tool is the big letter A.
- Hint: Click on the page, then type.
- Demo: tool text
- Solve: tool text; text name1 20 60 Maker

```check
count: {type: text, min: 1}
```

## Step: pick-font
Make the text bold.
1. With the text tool still active, select your text (Ctrl+A selects all of it).
2. In the bar above the page, change the style box from Normal to Bold. Any weight of 600 or more passes.

- Hint: Look for Bold in the style list.
- Hint: Chunky fonts survive best.
- Solve: css name1 font-weight bold

```check
object: {type: text, font_weight: {min: 600}}
```

## Step: to-path
Turn the text into a shape.
1. Click the select tool (the arrow), then click your text.
2. Open the Path menu and click Object to Path (Shift+Ctrl+C).

- Hint: Shift+Ctrl+C is the shortcut.
- Hint: The text should not be editable afterwards.
- Solve: tool select; select name1; action app.object-to-path

```check
all:
  - "no": {type: text}
  - count: {type: path, min: 1}
```

## Recap
New text is black with no outline, which is already an engrave, so there was nothing more to set.
Always convert text last. Keep a copy of the file first in case you need to change the words.

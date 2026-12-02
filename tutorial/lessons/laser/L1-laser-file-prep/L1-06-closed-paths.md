---
id: L1-06-closed-paths
title: Close the gaps
module: L1
minutes: 10
requires: [L1-05-words-to-shapes]
unlocks: {tools: [node], commands: [join-nodes]}
setup: {open: media/L1-06-open-shape.svg}
---
If a cut shape has a gap, the laser cuts a line, not a shape, and the part falls out ragged or not at all. We find the gaps and close them.

## Step: node-tool
Pick the node tool, then click the open shape.

- Hint: Press N.
- Hint: It is the second tool in the toolbox.
- Demo: tool node; select shape

```check
tool_active: node
```

## Step: find-ends
Click the two end nodes of the shape, the ones with a gap between them.

- Hint: Zoom in on the top left corner.
- Hint: Hold Shift to add the second node.
- Demo: tool node; select shape

```check
selected_nodes: {count: 2}
```

## Step: join
With both nodes selected, press Join Selected Nodes.

- Hint: It is the first icon in the node tool's top bar.
- Hint: Shift+J joins them.

```check
path: {id: shape, closed: true}
```

## Step: self-cross
Check the shape does not cross itself. If it looks like a figure of eight, undo and try again.

- Hint: Zoom in where the two ends met.
- Hint: Undo with Ctrl+Z and pick the nodes again.

```check
path: {id: shape, self_intersect: false}
```

## Recap
Closed means one unbroken loop. The pre-flight check tests this.

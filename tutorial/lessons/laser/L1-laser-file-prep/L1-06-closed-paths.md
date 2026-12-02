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
Switch to the node tool.
1. Click the node tool (second in the tool bar), or press N.
2. Click the open shape. Small squares (its nodes) appear.

- Hint: Press N.
- Hint: It is the second tool in the toolbox.
- Demo: tool node; select shape
- Solve: tool node; select shape

```check
tool_active: node
```

## Step: find-ends
Select the two end nodes on either side of the gap.
1. Zoom in on the gap at the top left of the shape (press + to zoom).
2. Click one end node, then hold Shift and click the other.

- Hint: Zoom in on the top left corner.
- Hint: Hold Shift to add the second node.
- Demo: tool node; select shape
- Solve: skip picking single nodes needs the on-canvas node handles, so check it by hand

```check
selected_nodes: {count: 2}
```

## Step: join
Close the gap.
1. With both end nodes selected, click Join Selected Nodes, the first button in the bar above the page.
2. Or press Shift+J.
3. If the shape now looks like a figure of eight, press Ctrl+Z and pick the two end nodes again.

- Hint: It is the first icon in the node tool's top bar.
- Hint: Shift+J joins them.
- Solve: attr shape d M 20 20 L 80 20 L 80 80 L 20 80 Z

```check
path: {id: shape, closed: true, self_intersect: false}
```

## Recap
Closed means one unbroken loop. The pre-flight check tests this.

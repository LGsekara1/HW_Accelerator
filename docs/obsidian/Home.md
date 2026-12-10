# HW Accelerator

- [Project overview](Project%20Overview.md) maps the Quartus projects to their roles and entry points.

## Projects

### Accelerator development

- 🔵 [MatMul](Projects/MatMul.md)
- 🟢 [NewCustomIP](Projects/NewCustomIP.md)
- 🟠 [Stereo SAD](Stereo%20SAD.md)
  - [SAD0.2 Windows and Nios](Projects/SAD/SAD0.2.md)
  - [SAD SDRAM optimization handoff](Projects/SAD/SAD%20SDRAM%20Optimization%20Handoff.md)

### Nios V platform and profiling

- 🟣 [NiosV](Projects/NiosV.md)
- 🟡 [Test](Projects/Test.md)

## Explore the graph

With Graph Views enabled, open Graph view and choose **Structure** to follow links from Home through projects to their components. Shift-click a project and use **Fold / unfold selected** to collapse or expand its branch. Shift-click two notes and use **Trace path** to see how they connect. Use **Overview** for the project colors shown above. [Graph Views plugin](https://community.obsidian.md/plugins/graph-views)

Open a project's local graph at depth 2 to see its components and the notes they link to. Source paths in the notes are relative to the repository root.

Update the affected notes alongside project changes. From the repository root, run `python scripts/sync_docs.py` to copy the project overview into the root README.

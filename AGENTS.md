# Repository instructions

- Keep the existing Quartus, Platform Designer, RTL, Nios V software, and BSP paths unless the task calls for moving them. Treat the nested stereo accelerator checkout as a separate repository.
- In the same change as a user-visible project update, revise the affected Obsidian notes under `docs/obsidian/`. Update `docs/obsidian/Project Overview.md` when the project map, entry points, or reported status changes. Record validation only when it has been performed.
- Link new project notes from `docs/obsidian/Home.md` and component notes from the relevant project or component. Use relative Markdown links between vault notes so Obsidian can show them in Graph view.
- Before finishing a repository edit, run `python scripts/sync_docs.py` from the repository root and include any resulting README changes in the same diff. Keep hand-written README content outside the generated section.

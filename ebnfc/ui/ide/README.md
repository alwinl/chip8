# ebnfc IDE

The IDE uses raylib and Dear ImGui, following the GUI dependencies already used
by the CHIP-8 tools in this repository. Configure and build it from the
repository root:

```sh
cmake -S . -B build
cmake --build build --target ebnfc_ide
```

Run `build/ebnfc/ui/ide/ebnfc_ide` from the repository root. The Documents panel opens
grammar files under `ebnfc/doc`; the path field can also open a grammar from
elsewhere. Edit the source and use File > Save to persist changes. The Build
menu provides tokenization, parsing, JSON, DOT, graph, AST-header, and
transformation actions. Generated text appears in Output, and Graph shows a
visual overview of grammar rule references. Documents, Grammar Source,
Inspector, File, and Build Status are dockable and resizable windows; drag a
window tab to rearrange the default IDE layout.

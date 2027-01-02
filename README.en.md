# Atomotheca

**Explore the atomic world.**

English | [简体中文](README.md)

Atomotheca is a modular chemistry visualization workspace built with C++17 and OpenGL. It combines molecular models, a 118-element periodic table, electron configurations, energy-level diagrams, atomic orbitals, electron clouds and ionic crystals inside a single desktop window with a splittable, Blender-style editor layout.

[![GitHub](https://img.shields.io/badge/github-repo-blue?logo=github)](https://github.com/smallinkfish1/Atomotheca)
[![License](https://img.shields.io/github/license/smallinkfish1/Atomotheca?color=blue)](LICENSE)
[![Language](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus&logoColor=white)](src)
[![OpenGL](https://img.shields.io/badge/OpenGL-3.3%20Core-blue)](#technology-stack)
[![Build](https://img.shields.io/github/actions/workflow/status/smallinkfish1/Atomotheca/build.yml?branch=main&logo=githubactions&logoColor=white)](https://github.com/smallinkfish1/Atomotheca/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/smallinkfish1/Atomotheca?include_prereleases&sort=semver&color=blue)](https://github.com/smallinkfish1/Atomotheca/releases)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey)](#getting-started)

[Overview](#overview) · [Workspace](#workspace) · [Features](#features) · [Technology Stack](#technology-stack) · [Getting Started](#getting-started) · [Project Status](#project-status) · [Roadmap](#roadmap) · [Development](#development) · [License](#license)

## Overview

Atomotheca is not only a molecule viewer. It is organised as a workbench: the window is divided into workspaces (`Atom`, `Periodic`, `Energy`); each workspace holds areas, and each area hosts an editor such as the 3D viewport, the periodic table, the energy-level diagram or the properties inspector. Areas can be split, joined, resized and switched to another editor type while the session keeps sharing one set of chemistry data.

The chemistry layer is data-driven and rule-based. Element records live in `assets/data/elements.json` (118 elements, H to Og), and electron configurations, shells and common ions are computed from Aufbau ordering with documented exception patches instead of being hard-coded per element. The same data layer feeds both the GUI and the headless `--dump*` commands, so chemistry behaviour can be verified without a GPU.

- **One source of truth per session** - the selected element, ion charge, display mode and lighting are shared by every editor, so changing the element in the periodic table updates the 3D atom model, the energy diagram and the 2D schematic immediately.
- **Composable layout** - workspaces and areas behave like an editor workbench rather than a fixed set of floating windows.
- **Deterministic verification** - chemistry tests and ASCII dumps run headless; the GUI adds the visual exploration on top.
- **Minimal dependencies** - C++17, OpenGL 3.3 Core, GLFW, Dear ImGui and a few bundled single-file libraries.

The workspace model is inspired by Blender's area layout, with the low-chrome, single-window feel of tiling compositors such as niri. An optional Vim-style `:` command bar and F3 search are planned for the workbench.

## Workspace

The `v0.8.0-alpha1` preview replaces the independent floating panels of the v0.6.0 UI with one workbench window managed by a host that owns the workspace model, the area tree and the editor dispatch.

> **Screenshots pending.** No real captures of the workbench are committed yet, and no placeholder images are added to this README. The planned files are listed in [`docs/assets/screenshots/README.md`](docs/assets/screenshots/README.md): `workbench-overview.png`, `molecular-view.png` and `atomic-visualization.png`.

### Workspaces and preset layouts

The top bar shows the `Atomotheca` title and the workspace tabs `Atom`, `Periodic` and `Energy` (`Edit` is reserved for a later stage and shown disabled). Switching tabs restores that workspace's layout and editor state.

| Workspace | Default editors |
|---|---|
| **Atom** | 3D Viewport + Properties |
| **Periodic** | Periodic Table + Properties |
| **Energy** | Energy Diagram + Properties |

Properties opens at its minimum allowed share (15% of the workspace) and can be resized by dragging the splitter. Each area is a leaf of a recursive split tree; a workspace can hold up to eight areas.

### Area operations

Every area has a `Menu` with:

- **Split Horizontal** / **Split Vertical** - split the area side by side (horizontal, along X) or stacked (vertical, along Y). Splitting the 3D viewport or an empty area creates a Properties area, which keeps the single-viewport policy.
- **Join Areas** - merge two sibling leaf areas into one. The selected area survives with its editor and state; the sibling area is closed. Areas whose sibling is a subtree cannot be joined.
- **Change Editor** - switch the area to another editor type. Changing to the same type is a no-op; switching to another type resets that area's private state.
- **Close Area** - remove the area; the last remaining area in a workspace cannot be closed.

Splitters between areas can be dragged to rebalance sizes. The active area is highlighted.

### Editors

| Editor | Status in `v0.8.0-alpha1` |
|---|---|
| 3D Viewport | Active - renders the 3D scene into its area |
| Properties | Active - all property sections, scrollable |
| Periodic Table | Active |
| Energy Diagram | Active |
| 2D Schematic | Active |
| Library | Active - bundled sample molecules and current file info |
| Outliner | Placeholder |
| Output | Placeholder |
| Preferences | Placeholder |
| Edit | Reserved (disabled; planned for a later stage) |

### State and input

- **Per-area state** is owned by the area's editor instance. **Session state** (selected element and charge, display mode, lighting, orbital and cloud settings) is shared: replacing the periodic table with a 3D viewport and switching back keeps the selected element.
- **Splash**: when Atomotheca is launched without a molecule file, a dismissible splash card offers sample molecules, `Open...`, `About` and `Close`. Passing a file path on the command line skips the splash.
- **Mouse in the viewport**: hold the middle mouse button to orbit, use the wheel to zoom, click an atom to select it, `Shift`+click to add to the selection, and click empty space to clear it. Input is routed only when the pointer is inside the 3D viewport.
- **Editing**: toggles and sliders live in Properties (display mode, atom model, ionic crystal, orbitals, electron cloud, animation, lighting, background and more).

## Features

### Molecular Visualization

- Load `.mol` (V2000) and `.pdb` files; when a file has no bond table, bonds are inferred from covalent radii.
- Ball-and-stick and space-filling models with CPK element colours and two-light Blinn-Phong shading.
- Automatic centering and camera fit for the loaded molecule.
- Orbit camera with optional auto-rotation.
- Click-to-select with atom labels; inspect bond lengths and angles from the current selection.
- Bundled sample molecules: methane, methanol, ethanol, benzene and water (`.mol` and `.pdb`).

### Atomic Structure

- Data for all 118 elements (H to Og, periods 1-7) from `assets/data/elements.json`.
- 3D atom model: a nucleus of protons and neutrons surrounded by semi-transparent electron shells.
- 2D schematic view: a Bohr-style diagram of concentric shells and electron dots. It is a teaching schematic, not a physical trajectory model.
- Ion charge selection shared across editors, with common ions derived from chemistry rules.

### Periodic Table

- Full 18-group layout with 7 periods plus the lanthanide and actinide rows, coloured by element category.
- Element details: name, electronegativity, covalent and van der Waals radii, and oxidation states.
- Oxidation-state buttons switch the current ion used by the atom model, energy diagram and 2D schematic.

### Electron Configuration, Energy Levels and Transitions

- Electron configurations are computed by the chemistry rule engine (Aufbau ordering, exception patches, Pauli and Hund rules) rather than stored as strings.
- 2D energy-level diagram: every subshell is drawn as a row of orbital boxes with spin arrows, with `4s` below `3d`; scrollable and available for all 118 elements and their ions.
- Clicking an empty subshell above the highest occupied one excites a single electron and demonstrates absorption and relaxation (about 500 ms).
- Hydrogen-like transitions use the Rydberg formula; other elements use illustrative spectral lines from `assets/data/transitions.json`, with photon colours derived from wavelength.

### Orbitals and Electron Clouds

- 3D orbital shapes for `s`, `p` and the five `d` orbitals, generated from the angular part of spherical harmonics with a Fresnel-style edge highlight. The subshell list follows the current atom.
- Electron cloud point clouds sampled from the probability density `|R_nl(r) * Y(theta, phi)|^2` for `n = 1-6` and `s`/`p`/`d` angular functions, including visible radial nodes and wave-function sign colouring.
- Cloud statistics (mean radius and the `r98` radius) are shown in Properties.

### Ionic Crystals

- Sodium chloride rock-salt structure with 1x1x1 to 3x3x3 repetition.
- Ion sizes follow the Shannon six-coordinate ionic radii so the relative scale of Na+ and Cl- is preserved.
- NaCl is currently the only bundled crystal.

### Headless CLI

`molecule_viewer` also ships with deterministic commands that need no window or GPU and are used as regression checks:

- `--dump <symbol>`, `--dump-table`, `--dump-levels <symbol>`, `--dump-shells <symbol> [charge]`, `--dump-atom3d <symbol> [charge]`
- `--dump-crystal <name> [repeat]`, `--dump-transition <symbol> [charge] [from to]`, `--dump-orbital [shape]`, `--dump-cloud [n+shape]`, `--dump-cache-stats`

Run `molecule_viewer --help` for the full option reference.

## Technology Stack

| Layer | Technology |
|---|---|
| Language | C++17 |
| Graphics | OpenGL 3.3 Core (GLSL 330) |
| Windowing / input | GLFW 3.3+ |
| UI | Dear ImGui v1.90.9 (custom area layout, no docking branch) |
| GL loader | GLAD (bundled) |
| Math | GLM (bundled; system package also supported) |
| JSON | nlohmann/json 3.11.3 (bundled single header) |
| Build system | CMake 3.16+ |
| Tests | CTest |

Data tables (elements, transitions, crystals) are JSON files under `assets/data/`.

## Getting Started

### Requirements

- CMake 3.16 or newer and a C++17 compiler (GCC 9+, Clang 10+ or MSVC 2019+).
- A GPU driver with OpenGL 3.3 Core support.
- GLFW 3.3 or newer and GLM (system packages on Linux, vcpkg on Windows, or source fallback as described below).
- Dear ImGui v1.90.9 - not committed to the repository; clone it into `external/imgui` before configuring.

### Which branch to build

`main` currently holds the v0.6.0 stable baseline. The workbench described in this README lives on the `dev-ui-blender` branch and is published as the `v0.8.0-alpha1` pre-release. Build `dev-ui-blender` (or download the prebuilt package from [Releases](https://github.com/smallinkfish1/Atomotheca/releases)) to try it:

```bash
git clone -b dev-ui-blender https://github.com/smallinkfish1/Atomotheca.git
cd Atomotheca
```

### Linux (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install build-essential cmake git libglfw3-dev libgl1-mesa-dev libglm-dev

git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

Notes:

- GLAD, GLM and nlohmann/json are bundled in `external/`; GLFW uses the system `glfw3` package when found, otherwise CMake falls back to `external/glfw` if you cloned the GLFW sources there.
- `external/imgui` is required; `external/glfw` is optional on native Linux builds.

### Windows (MSVC + vcpkg)

The CI workflow builds Windows with MSVC and vcpkg static triplets:

```powershell
git clone --depth 1 --branch v1.90.9 https://github.com/ocornut/imgui.git external/imgui
vcpkg install --classic glfw3:x64-windows-static glm:x64-windows-static

cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static `
  -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The executable is `build/Release/molecule_viewer.exe`. A prebuilt Windows x64 archive is attached to tagged releases.

### Run

```bash
./build/molecule_viewer                      # default sample (methane) + splash
./build/molecule_viewer assets/benzene.mol   # open a file directly, no splash
```

`assets/` and `src/shaders/` are located in the current working directory, then next to the executable, then in its parent directory, so running from the repository root or from `build/` both work. If you copy the executable elsewhere, copy `assets/` and `src/shaders/` with it (or run `cmake --install build --prefix <dir>`).

### Tests

```bash
ctest --test-dir build --output-on-failure
```

On `dev-ui-blender` (v0.8.0-alpha1) CTest runs 9 groups: `element_data`, `crystal_data`, `chemistry_data`, `command`, `mode`, `layout`, `workspace`, `editor_registry` and `viewport`. On `main` (v0.6.0) it runs the 5 data/logic groups. The tests do not create a window and do not need a GPU.

## Project Status

**Current preview: `v0.8.0-alpha1`** - Stage E (workbench) milestones W0 and W1 are complete on `dev-ui-blender`. `main` still holds the `v0.6.0` stable baseline; the workbench is planned to converge at `1.0.0`. See [`IMPLEMENTATION_STATUS.md`](IMPLEMENTATION_STATUS.md) for the authoritative status table and evidence.

### Available now

- All v0.6.0 chemistry visualisation features (molecules, 118-element periodic table, electron configurations, energy levels and transitions, orbitals, electron clouds, 3D atom model, 2D schematic, NaCl crystal).
- The workbench host: `Atom` / `Periodic` / `Energy` workspaces with preset layouts; split, join, close and editor switching; workspace tabs with preserved per-workspace state; dismissible startup splash.
- Migrated editors in the new layout: 3D Viewport, Properties, Periodic Table, Energy Diagram, 2D Schematic and Library; 3D rendering and atom labels clipped to the viewport area; mouse orbit/zoom/pick routed only inside the viewport.

### Known limitations

- `Outliner`, `Output` and `Preferences` exist in the editor menu as placeholders; their functionality arrives in W2.
- Global keyboard shortcuts of the v0.6.0 UI are not yet mapped onto the workbench (planned for W2); use the Properties panel and workspace controls. `Ctrl+O` still opens the legacy file dialog.
- Layout and workspace state are kept for the current session only and are not persisted between runs.
- Only NaCl is available as an ionic crystal; 3D shapes cover `s`, `p` and `d` orbitals (no `f` shapes yet); non-hydrogen transition wavelengths are illustrative.
- The previous floating-panel UI remains temporarily reachable through the hidden `--legacy-ui` flag until the old path is removed in W2.
- The WebAssembly target is not part of the workbench preview.

## Roadmap

- **Workbench completion (W2-W3 -> 1.0.0)** - *In progress*: viewport chrome and interaction, command bar/search with the Output editor, Properties tabs and Outliner, Library/Preferences, legacy shortcut aliases, removal of the legacy UI path, full theme/icons/fonts and responsive polish.
- **Stage F (1.1.0)** - *Planned*: atom browsing enhancements such as 3D electron motion, shell spacing/focus and a textbook-style 2D schematic.
- **Stage P (1.2.0)** - *Planned*: GregTech-inspired periodic table styling and material visualization.
- **Stage G (1.3.0)** - *Planned*: molecular editor (the reserved `Edit` workspace).
- **Stage H (1.4.0)** - *Planned*: crystal/cell and ionic compound creation.
- **Web build (`web-v1.5.0`)** - *Planned*: WebAssembly version of the application.
- **2.0.0** - *Planned*: final consolidation.

Everything after the current preview is planned and may change; only the features listed under [Project Status](#project-status) are implemented today.

## Development

Contributor rules and the documentation map are in [`AGENTS.md`](AGENTS.md). Project documentation:

| Document | Contents |
|---|---|
| [`AGENTS.md`](AGENTS.md) | start-here rules, invariants and documentation map |
| [`ARCHITECTURE_REVIEW.md`](ARCHITECTURE_REVIEW.md) | architecture, layering and design decisions |
| [`PROJECT_INVENTORY.md`](PROJECT_INVENTORY.md) | capability inventory and repository map |
| [`IMPLEMENTATION_STATUS.md`](IMPLEMENTATION_STATUS.md) | implemented vs. planned status with evidence |
| [`BUILD_TEST_BASELINE.md`](BUILD_TEST_BASELINE.md) | build and test baseline |
| [`HANDOVER_REPORT.md`](HANDOVER_REPORT.md) | current handover notes and next steps |
| [`docs/data-sources.md`](docs/data-sources.md) | element data sources and uncertainty notes |
| [`docs/development/EXECUTION_PLAN.md`](docs/development/EXECUTION_PLAN.md) | development execution plan |

Implementation notes and release notes are kept on the [devlog branch](https://github.com/smallinkfish1/Atomotheca/tree/devlog).

## License

[MIT](LICENSE) © 2026-2027 small_inkfish

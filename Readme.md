# Campaign Raiders

A turn-based tactical roguelike on a hex grid, built with Unreal Engine 5.9 and C++.
See [description.md](description.md) for the game concept.

## Requirements

| Tool | Version / notes |
|---|---|
| Windows | Windows 10 or 11, 64-bit |
| Unreal Engine | **5.9**, installed from the Epic Games Launcher |
| Visual Studio Community 2026 | Supplies the C++ compiler only (any edition works) |
| Git + Git LFS | Git LFS is required: maps and assets are stored with it |
| Visual Studio Code | Recommended editor, with the Microsoft **C/C++** extension |

### Visual Studio components

In **Visual Studio Installer → Modify**:

1. **Workloads:** tick **Desktop development with C++**.
2. **Individual components:**
   - **MSVC Build Tools for x64/x86 (v14.50)**. Pick the entry that names v14.50 explicitly; the "(Latest)" entry alone may install a newer compiler that Unreal 5.9 does not accept.
   - **Windows 11 SDK (10.0.26100)** or newer.

The exact compiler and SDK versions Unreal expects are listed in
`<UnrealEngine>/Engine/Config/Windows/Windows_SDK.json`.

## Installation

### 1. Clone the repository

```bash
git lfs install
git clone https://github.com/Imarne01/Campaign-Raiders.git
cd Campaign-Raiders
```

If you cloned without Git LFS installed, run `git lfs pull` afterwards. Otherwise `.uasset` and `.umap` files are only small pointer files and the editor cannot open them.

### 2. Generate project files

Right-click **MyProject.uproject** → **Generate Visual Studio project files**
(on Windows 11 it may be under **Show more options**).

This creates `MyProject.code-workspace` (and/or a `.sln`), which are not stored in Git.

If generation fails with a message about an invalid Win64 SDK or a missing toolchain, check the Visual Studio components above.

### 3. Build

With the Unreal Editor **closed**:

1. Open **MyProject.code-workspace** in VS Code (**File → Open Workspace from File…**).
2. Run **Terminal → Run Build Task…** (`Ctrl+Shift+B`) → **MyProjectEditor Win64 Development Build**.

You can also just double-click `MyProject.uproject`. Unreal offers to build the missing modules on first launch.

### 4. Open the project

Double-click **MyProject.uproject**. The **TemplateBattle** map opens, and you can press **Play** to view the battlefield.

## Development workflow

- **Changes inside `.cpp` function bodies:** keep the editor open and press **`Ctrl+Alt+F11`** (Live Coding).
- **Changes to `.h` files** (new properties, functions, classes): close the editor, build with `Ctrl+Shift+B`, then reopen. Do not save levels after a header change until a full build has succeeded; otherwise actors in the level can fail to load.
- Do not build from VS Code while the editor is open. Unreal Build Tool refuses while Live Coding is active.
- After adding new source files, regenerate project files so VS Code IntelliSense picks them up.

## Troubleshooting

| Problem | Fix |
|---|---|
| `#include` errors / `CoreMinimal.h` not found in VS Code | Open the **.code-workspace** file, not the plain folder, and make sure project generation succeeded. |
| `Cannot open include file: 'X.generated.h'` | The header is missing `UCLASS()`/`USTRUCT()` + `GENERATED_BODY()`, or Live Coding was used for a header change. Fix the header and do a full build with the editor closed. |
| `CreateExport: Failed to load Outer for resource ...` when opening a map | An actor was saved while its class was mid-change. Do a full build, delete the actor from the level, place it again and save. |
| Assets fail to load / maps look empty after cloning | Git LFS files were not downloaded: run `git lfs install` and `git lfs pull`. |

## Project structure

```
Config/        Engine and project settings
Content/       Maps, materials, data assets (Git LFS)
Source/        C++ source code (MyProject module)
MyProject.uproject
```

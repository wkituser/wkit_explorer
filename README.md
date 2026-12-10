# 🗂️ wkit explorer

<p align="center">
  <b>A minimal, ultra-lightweight file explorer for Windows — built with pure C++ & WinAPI.</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.0-blue?style=for-the-badge" alt="Version">
  <img src="https://img.shields.io/badge/platform-Windows-green?style=for-the-badge" alt="Platform">
  <img src="https://img.shields.io/badge/size-~80_KB-orange?style=for-the-badge" alt="Size">
  <img src="https://img.shields.io/badge/license-MIT-yellow?style=for-the-badge" alt="License">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/RAM-~5_MB-4CAF50?style=flat-square" alt="RAM">
  <img src="https://img.shields.io/badge/EXE-~80_KB-2196F3?style=flat-square" alt="EXE">
  <img src="https://img.shields.io/badge/runtime-none-red?style=flat-square" alt="No runtime">
</p>

---

## 📁 Repository Contents

This repository contains both the pre-compiled executable and the full open-source project files.

| File / Folder | Description |
|---------------|-------------|
| `wkit.exe` | **Pre-compiled executable**. Ready to run on Windows x64. No installation required. |
| `Wkit Explorer Remastered/` (or root) | **Source code**. The complete C++ WinAPI project to build and modify the explorer. |
| `README.md` | This documentation file. |

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🚀 **Ultra-light** | ~80 KB executable, ~5 MB RAM — 5–10× lighter than Windows Explorer |
| 🧭 **Navigation** | Back / Forward buttons + editable path bar with history |
| 🖼️ **Real icons** | Native system icons via `SHGetFileInfo` (folders, files by type) |
| 📋 **Context menu** | Right-click (or left-click) anywhere for actions |
| 📊 **File Info** | Built-in info panel: size, dates, attributes, extension |
| 🔍 **Properties** | Opens native Windows Properties dialog |
| 🪟 **Open in Explorer** | Jump to the selected item in standard Windows Explorer |
| 📎 **Copy path** | One-click path copy to clipboard |
| ℹ️ **About dialog** | Help → Info with project details |
| 🎯 **Zero dependencies** | No .NET, no Electron, no runtime — pure WinAPI |

---

## 🚀 Quick Start (Using the Executable)

1. Download the latest release or clone this repository.
2. Locate the **`wkit.exe`** file in the root directory.
3. Double-click to run. *(If Windows SmartScreen warns you, click "More info" -> "Run anyway" — it's a standard unsigned WinAPI app).*
4. Navigate your files with minimal resource usage!

---

## 🛠️ Building from Source

If you want to modify the code or build it yourself, here is how to compile the project.

### Option 1 — Visual Studio 2022 (Recommended)
1. Install [Visual Studio 2022 Community](https://visualstudio.microsoft.com/).
2. Select the **Desktop development with C++** workload during installation.
3. Open the project folder in Visual Studio.
4. Set configuration to **Release** and platform to **x64**.
5. Build the solution (`Ctrl + Shift + B`). The executable will be in the `x64/Release/` folder.

### Option 2 — MinGW-w64 (Command Line)
If you prefer a lightweight compiler setup (e.g., via MSYS2):

```bash
# Install MinGW-w64 via MSYS2 if you haven't already
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make

# Compile the source code
g++ src/main.cpp -o wkit.exe -mwindows -lcomctl32 -lole32 -lshlwapi -lshell32 -municode

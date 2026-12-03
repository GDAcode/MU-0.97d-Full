# MU Online 0.97d — Full Package (Client Source + Client + Server)

Welcome to the ultimate repository for studying, preserving, and running MU Online 0.97d. 

Inspired by meticulous reverse-engineering projects across the community, this repository provides a **true 1:1 port of the popular 0.97.2 client binary (`main.exe`)**—famously used by classic servers like JamaikaMu and SpiderMu—alongside the original Webzen server. Every function, packet layout, call order, and logic structure (including the original bugs) has been painstakingly reconstructed from the source binaries to guarantee absolute authenticity.

Everything needed to study and run the game is provided in a single package.

## 🗂️ Repository Structure

| Path | Description |
| :--- | :--- |
| `Source/Client/` | The complete C++ source code of the `0.97.2 main.exe`. **Rewritten function-by-function from the original Webzen binary.** Ready to compile in Visual Studio 2022 or 2026. |
| `Source/MuServer/` | The **1:1 ported source code of the original Webzen GameServer 0.96.40**, plus the EMU support servers (ConnectServer, JoinServer, DataServer). |
| `Client/` | The playable game client folder. Contains the required SpiderMu Data files alongside the compiled `main.exe` built from `Source/Client`. |
| `MuServer/` | The ready-to-run server environment. Includes all necessary server binaries, configuration files, SQL Server database scripts (`MuServer/Database`) and the administration tools (`MuServer/tools`). |
| `original/` | Contains the original, unmodified `0.97.2` Webzen binary (`main.exe`) that served as the base for the client reverse-engineering (MD5: `3b2c02ee4fae87d6a1840422cf97eb3d`). |

## ⚙️ The 1:1 Port & Client Source

The client source (`Source/Client/Main97d.sln`) builds the `Client/main.exe` (x86 architecture, Debug or Release). The platform toolset seamlessly follows your Visual Studio version (`v143` on VS 2022, `v145` on VS 2026).

**Command Line Build:**
```cmd
MSBuild Source\Client\Main97d.sln -p:Configuration=Release -p:Platform=x86
```

### Absolute Fidelity

To guarantee transparency and accuracy as a 1:1 port, **each function in `Source/Client/Main/src` corresponds directly to its counterpart in `original/main.exe`**, with the original memory address documented in a comment right above it. It shares the exact same logic, call order, struct sizes, and packet layouts as the Webzen release.

Any code that the original client does not have (such as modern QoL features or fixes) sits strictly behind preprocessor switches, with the original Webzen code completely preserved in the `#else` blocks.

### Customizations & Switches

- **`src/Dev/Dev.h`** 
  - `DEV_WINDOW_MODE`: Reads windowed mode settings from `Client/Settings.ini`.
  - `DEV_NO_LAUNCHER`: Bypasses the Webzen launcher, compiling the local server IP (`127.0.0.1:44405`) directly into the executable.
  - `ORACLE_TRACE`: A developer tool that records every network packet (default: off).

- **`src/Custom/Custom.h`**
  - `CUSTOM_TEX_RANGE`: Moves item textures past the original table limit (mirroring the behavior of SpiderMu's `Tex.dll`). This is essential for the provided SpiderMu Data; without it, newer wings, books, and potions render incorrectly using skill or terrain textures.
  - `CUSTOM_FIX_MINIMIZED_LOADING_WORLD`, `CUSTOM_FIX_MINIMIZED_KILL_GL`, `CUSTOM_FIX_INACTIVE_WINDOW_GRAB`: Minimizing in window mode. The original closes itself when minimized or inactive; window mode keeps it open, which left a black or frozen screen on return and made the window come back by itself the first two times it was minimized.
  - `CUSTOM_TRAY_MODE`: `F12` hides the game window to the system tray; a left click on the tray icon brings it back (`src/Custom/TrayMode.cpp`).
  - `CUSTOM_BACKGROUND_RUN`: The game keeps running while the window is inactive, minimized or in the tray (the original only runs the frame with the window active), so a character left leveling does not freeze.
  - `CUSTOM_KEY_FOCUS`: Game keys are only read with the game window in the foreground (`src/Custom/KeyFocus.cpp`). The original reads the physical keyboard with or without focus; required by `CUSTOM_BACKGROUND_RUN`.
  - `CUSTOM_FIX_REMOTE_ATTACK_RESTART`: Another character attacking with very high agility is no longer seen standing still: its attack animation is not restarted by every packet and follows the pace of its own attacks instead of the local hero's attack speed.
  - `CUSTOM_FIX_ATTACK_FRAME_SKIP`: Attacks and spells with very high agility. In the original the animation jumps over the frame that fires the strike, so nothing comes out while the button is held. The strike now fires when the action ends; the animation keeps its real speed.

### Binary Patches

Two distribution patches originally made inside the `.text` segment are integrated directly into this source:
1. **Item.bmd Checksum:** The validation test is inverted (`0x00479578`).
2. **Wing Formats:** The wing inside the character set is read using SpiderMu's format (`0x0045B426`), which perfectly matches the format sent by the server.

## 🚀 Quick Start Guide

1. **Initialize the Database:** Navigate to `MuServer/Database` and execute the SQL scripts to build the server databases.
2. **Start the Server:** Launch the server executables. For deeper server configuration, please refer to [`MuServer/README.md`](MuServer/README.md).
3. **Run the Game:** Open `Client/main.exe`. By default, it opens in a window (configured via `Client/Settings.ini`) and connects to `127.0.0.1:44405` automatically.
   - **Test Account:** Username `test` / Password `test`.

> **⚠️ Security Warning (before exposing the server)**
> - **Delete the `test` account or change its password** (created by `MuServer/Database/create_account.sql`) before opening the server to the internet or a LAN: everyone knows `test` / `test`.
> - The installed `MuServer/EMU/config.xml` **contains the real database password** (`<Pass>`). Do not distribute or commit it; share a copy with `<Pass>CHANGE_ME</Pass>` instead.
> - Do not distribute the `_backup*` folders in the repository root: they are local copies and may contain the same password, logs and data.

> **⚠️ CheckSum Warning**
> The GameServer explicitly verifies the client executable. `MuServer/Data/lang/kor/CheckSum.dat` is pre-generated to match the `Client/main.exe` shipped in this repository. If you rebuild `main.exe`, the binary bytes will change, and the server will disconnect you immediately after character selection until you generate a new table for it. To fix it, run `MuServer/tools/CheckSumGen.exe`: it finds `Client/main.exe` and the table by itself, tells whether they match and rebuilds the table with one click, then restart the GameServer (source in `Source/MuServer/tools/checksum`).

## 🧰 Server Tools

Three administration tools ship ready to run in `MuServer/tools/`, each with its source in `Source/MuServer/tools/`. They find the server and client folders by themselves, speak English, Portuguese, Spanish and Vietnamese, and save nothing until you click **Save** (the previous data is backed up first).

| Tool | What it is for |
| :--- | :--- |
| **ZoneEditor** | Accounts, bans, characters, inventory and vault, straight in the SQL Server database. Items are drawn in 3D as in the game, with the game tooltip. |
| **ZoneTool** | The game data that must match on both sides: `item(Kor).txt` ↔ `Item.bmd`, skills, gates, quests, monster names, plus client texts, chat filters, server messages, shops and event bags. |
| **CheckSumGen** | Rebuilds `CheckSum.dat` after you recompile `main.exe`. |

| ZoneEditor: inventory | ZoneTool: shops |
| :---: | :---: |
| ![ZoneEditor inventory](docs/tools/zoneeditor-inventory.png) | ![ZoneTool shops](docs/tools/zonetool-shops.png) |

Step-by-step instructions for each tool: [`MuServer/README.md`](MuServer/README.md#4-tools-muservertools).
> `MuServer/tools/ZoneEditor.exe` edits accounts, characters, inventory and vault straight in the SQL Server database. It reads the connection from `MuServer/EMU/config.xml`, does not save the character, inventory or vault of an account that is online, and copies the stored inventory or vault to `backup\` before saving. Items appear in 3D as in the game, read from `Client/Data` (with a switch for the simple mode), and the tooltip follows the interface language. See `MuServer/README.md` (source in `Source/MuServer/tools/editor`).

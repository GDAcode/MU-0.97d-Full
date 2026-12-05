# MU Online 0.97d server: GameServer 0.96.40 + EMU

A rebuild of the MU Online GameServer 0.96.40 from source, plus the EMU support servers
(ConnectServer, JoinServer, DataServer), ready to run with the 0.97d client.

```
Source/MuServer/   source code (GameServer, EMU, ZoneEmu window library)
MuServer/          ready to run: GameServer, EMU, Data, Start.bat, Stop.bat
MuServer/Database/ SQL Server scripts
```

## Ports

| Server | Port |
|---|---|
| ConnectServer | 44405 (client connects here) |
| GameServer | 55901 |
| JoinServer | 44470 |
| DataServer | 55960, 55962 |
| ExDB, Ranking, Event (inside the DataServer) | 55906, 44455, 44456 |

## 1. Create the database

Needs SQL Server (any edition, Express works) running locally.

1. Open `MuServer/Database/create_database.sql` and replace `CHANGE_ME` with a password of your choice.
2. Put the same password in `<Pass>` of `MuServer/EMU/config.xml`.
3. Run the scripts as a sysadmin, from the repository root:

```
sqlcmd -S 127.0.0.1 -E -C -i MuServer\Database\create_database.sql
sqlcmd -S 127.0.0.1 -E -C -d MuOnline_GS09640 -i MuServer\Database\schema.sql
sqlcmd -S 127.0.0.1 -E -C -d MuOnline_GS09640 -i MuServer\Database\events.sql
sqlcmd -S 127.0.0.1 -E -C -i MuServer\Database\create_account.sql
```

`create_account.sql` creates the account `test` / `test`. Edit it for other accounts.

`create_database.sql` gives the `gs09640` login only `db_datareader`, `db_datawriter` and `EXECUTE` on
the procedures (the EMU and the ZoneEditor need nothing more). Databases created before 2026-12-03 gave it
`db_owner`; to reduce it, as a sysadmin: `ALTER ROLE db_owner DROP MEMBER gs09640`, then the three
lines of the script (`ALTER ROLE ... ADD MEMBER` and `GRANT EXECUTE`).

> **Security, before exposing the server to the internet or a LAN**
> - **Delete the `test` account or change its password** (ZoneEditor > Accounts, or
>   `UPDATE MEMB_INFO SET memb__pwd = '...' WHERE memb___id = 'test'`). Everyone knows `test` / `test`.
> - `MuServer/EMU/config.xml` **holds the real database password** of this install (`<Pass>`): do not
>   distribute it, do not commit it, do not send it with the server. Share a copy with `<Pass>CHANGE_ME</Pass>`.
> - Do not distribute the `_backup*` folders of the repository root either: they are local copies and may
>   hold the same password, logs and data.
`events.sql` adds the Korean event procedures (`SP_REG_*`) and their tables; it can also be run
later on an existing database.

## 2. Run

Run `MuServer/Start.bat`. It maps `MuServer/Data` to drive `M:` (the GameServer reads its data from
`M:\`), starts DataServer, JoinServer and ConnectServer, and then the GameServer. The GameServer
shows a "Using test server!" box at startup: click OK. `MuServer/Stop.bat` closes the GameServer
first and waits until it has saved the online characters (up to 60 s; then it asks before forcing it),
waits 5 s for the DataServer, then closes the EMU. It only touches the servers that run from this
`MuServer` folder and removes `M:` only if it points to `MuServer/Data` (`Start.bat` writes the marker
`MuServer/.subst_M`).

The four windows open in a 2x2 grid. Each one has a language button (EN, PT, ES, VI) at the top
right; the choice is saved in a `ZoneUi.ini` next to the exe (`Tile=0` there turns the grid off).

## 3. Client

Use the 0.97d client in `Client/` (it connects to `127.0.0.1:44405` by itself). The server is set up for it:

- version `0.97.04` and serial `EMUSrvZergNM097d` (`MuServer/Data/lang/kor/commonloc.cfg`);
- `MuServer/Data/lang/kor/CheckSum.dat` was generated from the client's `main.exe`. If the client
  exe changes, the GameServer disconnects players right after character select; open
  `MuServer/tools/CheckSumGen.exe`, click **Generate** and restart the GameServer;
- the item table (`item(Kor).txt`) matches the client's `Item.bmd`, so the attack-speed check does
  not disconnect players;
- wings in the character set use the format this `main.exe` reads;
- the speed-hack kick is on (`IsKickDetecHackCountLimit = 1`, since 2026-12-03, audit N16) and
  `IsIgnorePacketHackDetect = 0` in `MuServer/Data/commonserver.cfg`. The shortest interval the GameServer
  accepts between attacks or skills is `MinimumAttackSpeedTime = 60` ms (it was 200): a character with full
  agility (32767) attacks every 2 client frames, about 80 ms (70 to 84 ms measured on the server), so it
  is not disconnected; only a client faster than that is. With less agility the limit is still
  `AttackSpeedTimeLimit - speed x DecTimePerAttackSpeed`. To only log, set `IsKickDetecHackCountLimit = 0`.

## 4. Tools (`MuServer/tools/`)

| Tool | Use it to |
|---|---|
| `ZoneEditor.exe` | manage accounts, bans, characters, inventories and vaults in the database |
| `ZoneTool.exe` | edit the game data on the server and on the client at the same time |
| `CheckSumGen.exe` | rebuild `CheckSum.dat` after recompiling `main.exe` |

Open them where they are. Each one walks up the folders to find what it needs (`MuServer/EMU/config.xml`,
`MuServer/Data`, `Client/Data`), so there is nothing to configure when the repository layout is kept.
All three share the same rules:

- the language button at the top right switches between EN, PT, ES and VI;
- nothing is written until you click **Save** (Ctrl+S) or, in CheckSumGen, **Generate**;
- before writing, the previous data is kept: ZoneEditor and ZoneTool copy it to `backup\` next to the
  exe, CheckSumGen leaves a `CheckSum.dat.bak`;
- every save goes to the log panel; ZoneEditor and ZoneTool also write a `.log` file next to the exe
  (never passwords).

### 4.1 ZoneEditor: accounts, characters and items

![ZoneEditor accounts](../docs/tools/zoneeditor-accounts.png)

It connects with the `<DataBase>` settings of `EMU/config.xml`. If that fails, a dialog asks for the
server, database, user and password (the password stays in memory only).
A server other than this PC (not `127.0.0.1`, `localhost`, `(local)` or `.`) is only reached encrypted
(`Encrypt=yes` with the certificate validated, ODBC Driver 17/18 or Native Client 11); without that the
connection fails and the log says why. For a remote database, prefer an SSH/VPN tunnel to `127.0.0.1`.

| Screen | What you can do |
|---|---|
| **Accounts** | search by account or e-mail, create an account, change password and e-mail, ban and unban, delete (you type the account name to confirm); shows who is online, the last access and the IP |
| **Characters** | level, class, points, stats, zen, map and position, PK, and the flags Blocked, Items locked and GM; **Move to Lorencia** frees a stuck character, **Clear PK** clears the PK state |
| **Inventory** | the 12 equipment slots and the 8x8 grid of a character, plus its zen |
| **Vault** | the 8x15 grid of an account, plus the vault zen and password |

![ZoneEditor inventory](../docs/tools/zoneeditor-inventory.png)

To give an item:

1. In **Accounts**, select the account and click **Characters**; select the character and click
   **Inventory** (or **Vault** for the account vault).
2. In the **Item** panel, pick the **Group** and the **Item** (type to search), then the level, option,
   skill, luck and the excellent options.
3. Click **New item**: it goes to the first free space that fits. To equip it, click the equipment slot
   first.
4. Drag an item to move it. **Duplicate**, **Remove** and **Copy to vault** act on the selected item.
5. Click **Save**.

Hover an item to see the game tooltip, in the language of the interface:

![ZoneEditor tooltip](../docs/tools/zoneeditor-inventory-tooltip.png)

Good to know:

- The character, inventory and vault of an account that is **online** are not saved: the GameServer keeps
  them in memory and writes them back when the player leaves. Ask the player to log out first. Account
  data (e-mail, password, ban) can be saved after a confirmation.
- **Restore / import** loads a file from `backup\` back into the grid; **Export** writes the current one.
- Items are drawn from the models in `Client/Data`. The checkbox **Items in 3D, as in the game** (also in
  the **File** menu) switches to a simple drawing; without the client folder the editor uses it by itself.
  **File > Client folder** picks another client.
- With `<MD5>true</MD5>` in the JoinServer settings, creating accounts and changing passwords are disabled.

### 4.2 ZoneTool: game data on both sides

![ZoneTool items](../docs/tools/zonetool-items.png)

Some data exists twice: a text file the server reads and a `.bmd` the client reads. If they drift apart,
players see one thing and the server does another. ZoneTool opens both in a single table and writes both.
It needs no database.

| Screen | Server file | Client file |
|---|---|---|
| Items | `Data/lang/kor/item(Kor).txt` | `Data/Local/Item.bmd` |
| Skills | `Data/lang/kor/skill(Kor).txt` | `Data/Local/Skill.bmd` |
| Gates | `Data/gate.txt` | `Data/Gate.bmd` |
| Quests (NPC and name) | `Data/lang/kor/Quest(Kor).txt` | `Data/Local/Quest.bmd` |
| Monsters | `Data/Monster.txt` | `Data/Local/Npcname(chs).txt` |
| Client texts, NPC dialogs | | `Text.bmd`, `Dialog.bmd` |
| Chat filter, name filter | | `Filter.bmd`, `FilterName.bmd` |
| Server messages | `Data/message_kor.wtf` | |
| commonloc.cfg | `Data/lang/kor/commonloc.cfg` | |
| Shops, Event bags | `Data/shop*.txt`, `Data/eventitembag*.txt` | |

Each screen has one row per side with the path of the open file and **Open...**, **Save as...** and
**Close**, so you can load any file from anywhere; a screen also works with one side only.

To change an item on both sides:

1. Open **Items**. A cell in red means the server and the client disagree; **Only differences** lists just
   those rows.
2. Edit the cell (double click, F2 or Enter) or use the fields on the right. A common column is written
   to both files; columns marked `[S]` or `[C]` exist on one side only.
3. **Server → client** and **Client → server** copy the selected rows from one side to the other. The
   item name has one column per side and is not copied unless you ask for it in the **Edit** menu.
4. Click **Save**. Then restart the GameServer and send the changed client file to your players.

Shops and event bags open one file at a time. A shop shows the NPC that uses it and the 8x15 grid as the
GameServer fills it, in the order of the file, with the items in 3D:

![ZoneTool shops](../docs/tools/zonetool-shops.png)

- **Add item** inserts the item picked in the search box; **Move up** and **Move down** change the order,
  which is what decides the place of each item in the shop. An item that does not fit is marked in red.
- An event bag shows which box or monster drops it.

![ZoneTool event bags](../docs/tools/zonetool-bags.png)

Good to know:

- The values are checked before saving (field size in the `.bmd`, text length, number of entries); the
  log says which row and field failed.
- The client checks a checksum inside `Item.bmd`, `Skill.bmd` and the two filters; ZoneTool rewrites it.
- `commonloc.cfg` holds the client version and serial the GameServer accepts: they must match `main.exe`.
- Server files are read as code page 949 and client files as 1252; the **File** menu changes it.

### 4.3 CheckSumGen: after recompiling the client

![CheckSumGen](../docs/tools/checksumgen.png)

The GameServer checks the client executable against `Data/lang/kor/CheckSum.dat`. After you rebuild
`main.exe`, players are disconnected right after character select until the table is rebuilt:

1. Open `CheckSumGen.exe`. It finds `Client/main.exe` and the table and says whether they match.
2. If they do not match, click **Generate** (F5). The previous table is kept as `CheckSum.dat.bak`.
3. Restart the GameServer.

You can also drag a `main.exe` onto the window, or run `CheckSumGen.exe main.exe OUTPUT` from a script.

Source of the three tools: `Source/MuServer/tools/editor`, `tools/zonetool` and `tools/checksum`.

## 5. Build from source

Visual Studio 2022 or 2026 with "Desktop development with C++" (MFC not needed).

GameServer (CMake comes with Visual Studio), from `Source/MuServer/`:

```
cmake --preset vs2022-win32
cmake --build --preset release
```

With Visual Studio 2026 use `--preset vs2026-win32` and `--preset release-vs2026`.

Output: `Source/MuServer/build/vs2022-win32/Release/GameServer.exe` (`build/vs2026-win32/...` with VS 2026) (copy `mumsg.dll` next to it, or use the
one in `MuServer/GameServer`).

ZoneEditor, ZoneTool and CheckSumGen are separate projects, also from `Source/MuServer/`:

```
cmake -S tools/editor -B build/editor -A Win32
cmake --build build/editor --config Release
```

(use `tools/zonetool` and `build/zonetool` for ZoneTool, `tools/checksum` and `build/checksum` for
CheckSumGen). Output: `build/editor/Release/ZoneEditor.exe`; copy it to `MuServer/tools/`.

EMU, from a "Developer Command Prompt" of Visual Studio in `Source/MuServer/` (or open
`servers\spider-emu\EMU\EMU_tres.slnf` in Visual Studio). The projects use the installed toolset and
Windows SDK 10; `servers/spider-emu/Directory.Build.props` gives them the include and lib folders:

```
msbuild servers\spider-emu\EMU\EMU_tres.slnf -m -p:Configuration=Release -p:Platform=Win32
```

Output: `Source/MuServer/servers/spider-emu/EMU/Release/` (ConnectServer.exe, DataServer.exe, JoinServer.exe).
To keep the output out of the sources, add
`-p:ForceImportBeforeCppTargets=%CD%\servers\emu-build\emu-vs2022.props`: it goes to `Source/MuServer/build/emu/EMU/Release/`.
The old ExDB, EventServer and RankingServer projects (now inside the DataServer) and the VS 2008
GameServer project are in `Source/MuServer/_obsoleto/`. They
need `iconv.dll`, `libxml2.dll`, `zlib1.dll` and `config.xml` next to them (see `MuServer/EMU`).

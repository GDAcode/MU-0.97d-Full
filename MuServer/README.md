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
2. Put the same password in `MuServer/EMU/config.xml` (`<Pass>CHANGE_ME</Pass>`).
3. Run the scripts as a sysadmin, from the repository root:

```
sqlcmd -S 127.0.0.1 -E -C -i MuServer\Database\create_database.sql
sqlcmd -S 127.0.0.1 -E -C -d MuOnline_GS09640 -i MuServer\Database\schema.sql
sqlcmd -S 127.0.0.1 -E -C -i MuServer\Database\create_account.sql
```

`create_account.sql` creates the account `test` / `test`. Edit it for other accounts.

## 2. Run

Run `MuServer/Start.bat`. It maps `MuServer/Data` to drive `M:` (the GameServer reads its data from
`M:\`), starts DataServer, JoinServer and ConnectServer, and then the GameServer. The GameServer
shows a "Using test server!" box at startup: click OK. `MuServer/Stop.bat` closes everything and
removes `M:`.

The four windows open in a 2x2 grid. Each one has a language button (EN, PT, ES, VI) at the top
right; the choice is saved in a `ZoneUi.ini` next to the exe (`Tile=0` there turns the grid off).

## 3. Client

Use the 0.97d client in `Client/` (it connects to `127.0.0.1:44405` by itself). The server is set up for it:

- version `0.97.04` and serial `EMUSrvZergNM097d` (`MuServer/Data/lang/kor/commonloc.cfg`);
- `MuServer/Data/lang/kor/CheckSum.dat` was generated from the client's `main.exe`. If the client
  exe changes, the GameServer disconnects players right after character select; open
  `MuServer/CheckSumGen.exe`, click **Generate** and restart the GameServer;
- the item table (`item(Kor).txt`) matches the client's `Item.bmd`, so the attack-speed check does
  not disconnect players;
- wings in the character set use the format this `main.exe` reads.

## 4. Edit accounts, characters and items (ZoneEditor)

`MuServer/ZoneEditor.exe` is an editor for accounts, characters, inventory and vault, in a ZoneEmu-kit
window (language button EN, PT, ES, VI). Run it from `MuServer/`: it reads the SQL Server connection from
`EMU/config.xml` (`<DataBase>`) and the item names and sizes from `Data/lang/kor/item(Kor).txt`, looking
for them in up to 4 parent folders. If the connection fails, it opens a dialog to type the server, user
and password (the password stays in memory only).

- It does not save the character, inventory or vault of an account that is online
  (`MEMB_STAT.ConnectStat = 1`): the GameServer keeps them in memory and rewrites them on exit. Account
  data (e-mail, password, ban) can be saved after a confirmation.
- Nothing is saved until you click **Save** (Ctrl+S).
- Before saving an inventory or a vault, the blob stored in the database is copied to `backup\` next to
  the exe; **Restore** loads one of those files back.
- Every save is written to the window log and to `ZoneEditor.log` (never passwords).
- Items are drawn in 3D as in the game, using the files in `Client/Data`: the editor finds them by itself
  when the `Client` folder is next to `MuServer`, or you pick the folder in **File > Client folder**. A
  switch (**File > Items in 3D**, or the checkbox on the grid) goes back to the simple mode. The tooltip
  follows the language of the interface.

Source and details: `Source/MuServer/tools/editor`.

## 5. Build from source

Visual Studio 2022 with "Desktop development with C++" (MFC not needed).

GameServer (CMake comes with VS2022), from `Source/MuServer/`:

```
cmake --preset vs2022-win32
cmake --build --preset release
```

Output: `Source/MuServer/build/vs2022-win32/Release/GameServer.exe` (copy `mumsg.dll` next to it, or use the
one in `MuServer/GameServer`).

ZoneEditor and CheckSumGen are separate projects, also from `Source/MuServer/`:

```
cmake -S tools/editor -B build/editor -A Win32
cmake --build build/editor --config Release
```

(use `tools/checksum` and `build/checksum` for CheckSumGen). Output: `build/editor/Release/ZoneEditor.exe`.

EMU, from a "Developer Command Prompt for VS 2022" in `Source/MuServer/`:

```
msbuild servers\spider-emu\EMU\EMU_tres.slnf -m -p:Configuration=Release -p:Platform=Win32 ^
  -p:PlatformToolset=v143 -p:WindowsTargetPlatformVersion=10.0 ^
  -p:ForceImportBeforeCppTargets=%CD%\servers\emu-build\emu-vs2022.props
```

Output: `Source/MuServer/build/emu/EMU/Release/` (ConnectServer.exe, DataServer.exe, JoinServer.exe). They
need `iconv.dll`, `libxml2.dll`, `zlib1.dll` and `config.xml` next to them (see `MuServer/EMU`).

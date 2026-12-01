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

## 4. Build from source

Visual Studio 2022 with "Desktop development with C++" (MFC not needed).

GameServer (CMake comes with VS2022), from `Source/MuServer/`:

```
cmake --preset vs2022-win32
cmake --build --preset release
```

Output: `Source/MuServer/build/vs2022-win32/Release/GameServer.exe` (copy `mumsg.dll` next to it, or use the
one in `MuServer/GameServer`).

EMU, from a "Developer Command Prompt for VS 2022" in `Source/MuServer/`:

```
msbuild servers\spider-emu\EMU\EMU_tres.slnf -m -p:Configuration=Release -p:Platform=Win32 ^
  -p:PlatformToolset=v143 -p:WindowsTargetPlatformVersion=10.0 ^
  -p:ForceImportBeforeCppTargets=%CD%\servers\emu-build\emu-vs2022.props
```

Output: `Source/MuServer/build/emu/EMU/Release/` (ConnectServer.exe, DataServer.exe, JoinServer.exe). They
need `iconv.dll`, `libxml2.dll`, `zlib1.dll` and `config.xml` next to them (see `MuServer/EMU`).

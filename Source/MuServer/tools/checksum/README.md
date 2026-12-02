# CheckSumGen

Builds the GameServer's `CheckSum.dat` for a `main.exe`, in a ZoneEmu-kit window (`ui/zoneui`).

On entering the game the GS picks a key from 0 to 1023, the client answers with the sum of its
executable for that key and the GS compares it with that slot of the table
(`CMultiCheckSum::CompareCheckSum`, `0x0049C7F0`); if it differs, the client is disconnected right
after character select. Every rebuilt `main.exe` needs a new table.

## Usage

`MuServer\tools\CheckSumGen.exe` ships ready to run. It walks up to 4 folders looking for
`Client\main.exe` and `Data\lang\kor\CheckSum.dat`, checks whether the table matches and shows the
state:

- **Up to date:** nothing to do.
- **Out of date** or **Not created:** click **Generate** (or F5). The previous file is kept as
  `CheckSum.dat.bak`. Restart the GameServer so it loads the new table.

`main.exe` and `CheckSum.dat` can also be chosen with the buttons or dropped onto the window. With
the window open, rebuilding the client and switching back to it checks again. The language (EN, PT,
ES, VI) is saved in `ZoneUi.ini` next to the exe.

Without a window, for scripts: `CheckSumGen.exe main.exe OUTPUT` (exit code 0 if written).

## Build

A separate project, outside the GS build (static runtime, no VC redistributable needed). From
`Source/MuServer`:

```
cmake -S tools/checksum -B build/checksum -A Win32
cmake --build build/checksum --config Release
```

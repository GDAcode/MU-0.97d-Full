# MU Online 0.97d — full package (client source + client + server)

Everything needed to study and run MU Online 0.97d, in the same shape as the Kayito package:

| Path | What it is |
|---|---|
| `Source/Client/` | source of the 0.97d `main.exe`, rewritten from the binary function by function (Visual Studio 2022 or 2026) |
| `Source/MuServer/` | source of the GameServer 0.96.40 and of the EMU support servers (ConnectServer, JoinServer, DataServer) |
| `Client/` | the game client: SpiderMu `Data` + the `main.exe` built from `Source/Client` |
| `MuServer/` | the server, ready to run, and the SQL Server scripts (`MuServer/Database`) |
| `original/main.exe` | the original 0.97d binary the client source was rewritten from (MD5 `3b2c02ee4fae87d6a1840422cf97eb3d`) |

> ⚠ **Private repository.** The client data, the original `main.exe` and the server code come from
> Webzen and third parties. Do not make this repository public or redistribute it.

## Quick start

1. Create the database and start the server — see [`MuServer/README.md`](MuServer/README.md).
2. Run `Client/main.exe`. It opens in a window (`Client/Settings.ini`) and connects to
   `127.0.0.1:44405` by itself. Test account: `test` / `test`.

## The client source

`Source/Client/Main97d.sln` builds `Client/main.exe` (x86, Debug or Release). The platform toolset
follows the Visual Studio version (`v143` on 2022, `v145` on 2026).

```
MSBuild Source\Client\Main97d.sln -p:Configuration=Release -p:Platform=x86
```

Each function in `Source/Client/Main/src` is the port of its counterpart in `original/main.exe`, with
the address in a comment above it: same logic, same call order, same struct and packet layouts, same
bugs. Code that the original does not have sits behind switches, with the original code in the
`#else`:

- `src/Dev/Dev.h` — `DEV_WINDOW_MODE` (window from `Settings.ini`), `DEV_NO_LAUNCHER` (starts without
  the launcher, server `127.0.0.1:44405` built in), `ORACLE_TRACE` (records every packet; off).
- `src/Custom/Custom.h` — `CUSTOM_TEX_RANGE`: moves the item textures past the original table, as
  SpiderMu's `Tex.dll` does. The SpiderMu `Data` needs it; without it wings, books and potions are
  drawn with skill or terrain textures.

Two patches the distribution made inside the original `.text` are part of the binary and therefore
of the source: the `Item.bmd` checksum test is inverted (`0x00479578`), and the wing in the
character set is read in SpiderMu's format (`0x0045B426`). The server sends the wing in that format.

**The server checks the client executable.** `MuServer/Data/lang/kor/CheckSum.dat` matches the
`Client/main.exe` shipped here. A rebuilt `main.exe` has different bytes, and the GameServer
disconnects it right after character select until a new table is generated for it (the generator
is not part of this package).

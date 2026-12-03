# Obsolete sources (kept for reference, not built)

Moved here on 2026-12-02. Nothing in the build uses these files; they are kept only to compare with the
code that replaced them. They can be deleted.

| Folder | Replaced by |
|---|---|
| `spider-emu/ExDB Source` | the ExDB inside the DataServer (`servers/spider-emu/DataServer Source/Sources/Ex*.cpp`, `TEXManager.*`) |
| `spider-emu/EventServer Source` | `DataServer Source/Sources/ESProtocol.cpp` (port 44456) |
| `spider-emu/RankingServer Source` | `DataServer Source/Sources/RSProtocol.cpp` (port 44455) |
| `gameserver/GameServer.sln`, `GameServer.vcproj` | `Source/MuServer/CMakeLists.txt` (the VS 2008 project lacks 44 source files) |

The DataServer copies are not identical: they carry the fixes made since (see `AUDITORIA.html`). The
comments in the DataServer that say "copy of ExDB Source/..." refer to the folders here.

These projects were also removed from `servers/spider-emu/EMU/EMU_VS2015.sln`.

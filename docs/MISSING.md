# Files cited in the code that are not in this package

The comments of the source mention a few work files of the porting project that were not distributed.
They are notes, not build inputs: nothing fails to compile or run without them. When a comment cites one
of them, the information needed to follow it is in the comment itself (address in the binary, size, name);
the file was where it was first written down.

| File | Cited in | What it was (from the citations) |
|---|---|---|
| `docs/DESCOBERTAS.md` | 3 source files | notes on findings while reading the 0.97d binary |
| `OFFSETS-MAIN.md` | 7 source files | table of addresses / globals of the 0.97d `main.exe` |
| `CLAUDE.md` | 4 source files | working rules of the port (faithful port, `#ifdef` switches, comment format) |
| `tools/proximo_dado.py` | 1 source file | helper script to find the next defined datum after a global in the binary |

The rules that `CLAUDE.md` held are also written at the top of `Source/Client/Main/src/Custom/Custom.h`
(customs) and `Source/Client/Main/src/Dev/Dev.h` (development switches).

If the original files turn up, put them back in these paths; nothing else needs to change.

## Server

| File | State |
|---|---|
| `MuServer/GameServer/closeplayer.txt` | created (comment only): the "disconnect listed players" menu option reads one character name per line |
| `MuServer/Data/lang/eng`, `jpn`, `chs`, `tai`, `tha` | not in the package. `Language = 1..5` now falls back, file by file, to `lang/kor` and `message_kor.wtf` (logged); the language rules still apply. Put the real folders there to use them |
| Event procedures `SP_REG_*` | in `MuServer/Database/events.sql` (from the Webzen `db_script.txt` in the EventServer source; `SP_REG_HT_OFFLINE_GIFT` written by analogy) |

## Missing from `Client/`

| File | Effect | Fix |
|---|---|---|
| `Client/Data/Sound/aBat.wav` | the bat ambient sound (SOUND_BAT01) does not play | copy it from another 0.97d / 0.97k client's `Data/Sound` |
| `Client/MuPlayer.exe` | none since `CUSTOM_MUSIC_MCI`: the music plays through Windows MCI | optional: with it, the original player is used |
| `Client/config.ini`, `Client/partition.inf` | none: the port reads them but nothing uses the values (`m_Version`, `g_szPartitionName`) | not needed |
| `Client/Data2/` | none: only the editor mode (`UseDataOrData2Folder = 0`) reads it | not needed |
| `Client/mu.exe` | none with `DEV_NO_LAUNCHER` (on): without it, opening `main.exe` without arguments runs `mu.exe` | not needed while `DEV_NO_LAUNCHER` is on |

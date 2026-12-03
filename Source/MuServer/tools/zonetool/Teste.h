// Teste.h: the ZoneTool command-line modes, for the round-trip test and the windowless edit test. Neither
// opens the window; the result goes to the requested log file (UTF-8).
//
//   ZoneTool.exe /idaevolta <GS Data folder> <Client\Data folder> <log>
//     Loads every screen, builds each file without editing and compares byte by byte with the one on disk;
//     then writes them all (forced, with a backup next to the exe) and compares again.
//   ZoneTool.exe /script <GS Data folder> <Client\Data folder> <script> <log>
//     Applies the script lines (UTF-8, fields separated by TAB) and writes what changed:
//       set   <screen> <key> <column> <value>      (column: column number or its name in Portuguese)
//       setc  <screen> <key> <column> <value>      (client side only)
//       sets  <screen> <key> <column> <value>      (server side only)
//       dup   <tela> <modelo> <nova>
//       copia <screen> <key> sc|cs                 (server -> client or client -> server)
//       apaga <screen> <key>
//       desfaz <screen>
//       arquivo <screen> <name>                    (shops and bags: picks the file, e.g. shop2.txt)
//       item  <screen> <after> <group> <index>     (shops and bags: new item after the key; -1 at the end)
//       troca <screen> <key> <key>                 (shops and bags: swaps two rows)
//       confere <screen> <key> <column> <value>    (what the cell shows has to be the value)
//       grava                                      (writes now, as Ctrl+S: validation, write, reread)
//     "!" before a command: it has to fail (e.g. "!desfaz<TAB>gates" right after a "grava"). With a failed
//     command or a validation error nothing is written at the end (exit code 1). Each file written is reread
//     from disk and compared with what was assembled, and opened again with the reader of its side.
//     The key is the internal one (items: group*32+index; shops and bags: the order of the row in the
//     open file, starting at 0).

#pragma once

#include <string>

namespace teste {

// true if the command line asked for a test mode (and it already ran); codigo: the exit code.
bool Roda(const std::wstring& linha, int& codigo);

} // namespace teste

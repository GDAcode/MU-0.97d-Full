# ZoneTool

Editor for the data files of a MU 0.97d server built with this GS (GameServer 0.96.40) and the
0.97d `main.exe` client: the server txt files, the client `.bmd` files and the pairs that have to
move together (item, skill, gate, quest, monster name) in a single table. It uses a ZoneEmu-kit window
(`ui/zoneui`) with the interface in English, Portuguese, Spanish and Vietnamese. It does not use a
database: it works without SQL Server and with one side only (server only or client only).

## Usage

In the repack the exe lives at `MuServer\tools\ZoneTool.exe` (next to `ZoneEditor.exe`). It walks up
to 4 folders from the exe looking for:

- `Data\lang\kor\item(Kor).txt`: the GS `Data` folder (the server side);
- `Client\Data\Local\Item.bmd`: the `Client\Data` folder (the client side).

Both folders can also be chosen from the menu (File > Server folder / Client folder) and are kept in
`ZoneTool.ini` next to the exe (`[ZoneTool] PastaServidor`, `PastaCliente`). They only provide the
initial files (the default names in the table below) and the folder where the open dialog starts.

**One file per side.** At the top of each screen there is one row per side (server and client) with
the path of the open file and the buttons **Open...** (Windows dialog, filtered by the extension of the
side and with "all files"), **Save as...** and **Close**. Each side opens and closes on its own; the
screen works with one side only. You can also drag a file onto the window: it opens on the side of the
current screen whose name or extension matches. The last file opened by hand on each screen and side
is kept in `ZoneTool.ini` (`[Arquivos] <screen>.S` / `<screen>.C`) and reopened next time if it still
exists (changing the folder from the menu forgets the ones of that side).

A file that does not fit is not loaded: the reason goes to the log and what was open stays. A `.bmd`
must have the table size and, for those with a checksum, the checksum the client checks (`Text.bmd`
may even be one record shorter, like the repack one); a txt must have at least one entry in the
format of the GS reader (shops and bags may be empty). Swapping the file of a side with a pending
edit asks first (Save / Discard / Cancel).

Screens (sidebar; on the right, S+C, S or C says which sides were found, "edited" says there is an
unsaved change):

| Screen | Server | Client |
|---|---|---|
| Items | `lang\kor\item(Kor).txt` | `Local\Item.bmd` |
| Skills | `lang\kor\skill(Kor).txt` | `Local\Skill.bmd` |
| Gates | `gate.txt` | `Gate.bmd` (the one in the `Data` folder, which is what the client reads) |
| Quests (header: NPC and name) | `lang\kor\Quest(Kor).txt` | `Local\Quest.bmd` |
| Monsters (attributes and name) | `Monster.txt` | `Local\Npcname(chs).txt` (the name on the game screen) |
| Client texts | | `Local\Text.bmd` |
| NPC dialogs | | `Local\Dialog.bmd` |
| Chat / name filter | | `Local\Filter.bmd` / `Local\FilterName.bmd` |
| Server messages | `message_kor.wtf` | |
| commonloc.cfg | `lang\kor\commonloc.cfg` (only the keys the GS reads) | |
| Shops (one file at a time) | `shop*.txt` in the folder (the GS reads `shop0` .. `shop10`) | |
| Event bags (one file at a time) | `eventitembag*.txt` in the folder (the GS reads `eventitembag.txt` and `2` .. `12`) | |

In the table:

- **Edit:** double click, F2 or Enter on the cell (arrow keys pick the column; Tab goes to the next
  one; Esc cancels). The right panel shows the fields of the row with the name of each one (for items,
  only those of the group: weapon, armor, wing, ring, potion, scroll...); for texts, a larger editor
  with the byte counter and the Apply button.
- **Pair:** each common column shows the server value; when the client differs, `server ≠ client`
  appears in red. Editing a common column writes both sides. One-sided columns have `[S]` or `[C]` in
  the name. The server name and the client name are separate columns (the repack has the server in
  English and the client in Spanish): copying server → client and the reverse do not touch the name,
  except through the Edit > Copy the name menu, or when the entry is created on the other side.
  "Differences only" filters the rows with a difference or a change; Server → client and Client →
  server act on the selected rows, and the Edit menu has the version for all differences.
- **More:** search (Ctrl+F) across all columns, filter by group (items 0..15), sorting by the
  header, Ctrl+C / Ctrl+V copy and paste the row, Ctrl+D duplicates to a free index, Del deletes,
  Ctrl+Z undoes (per screen, until saved: saving clears the undo history). A changed cell is shown in yellow.
- **Save** (Ctrl+S; File > Save all): checks the limits first (field width in the `.bmd`, bytes of the
  text in the encoding of the file, number of entries) and says which row and field failed. For each
  file written, the previous one is copied to `backup\<date-time-milliseconds>\` next to the exe (`-2`, `-3`... if that folder already exists); the log goes to the
  window and to `ZoneTool.log`. After saving, the notice: a server file requires restarting the
  GameServer; a client file has to be distributed to the players.

## Shops and bags

One file at a time: the selector at the top lists the `shop*.txt` (or `eventitembag*.txt`) of the
server folder and marks with "edited" the ones with changes; **Open...** adds a file from anywhere to
the list. Each file keeps its own edits and its own undo, and switching files loses nothing; **Save**
writes all the changed ones. Below the selector, what the GS source says about the file:

- **Shop:** the NPC that opens it, by class (`gObjSetMonster`, `user.cpp:1586`): shop0 251, shop1 255,
  shop2 254, shop3 250, shop4 248, shop5 239 and 253, shop6 244, shop7 245, shop8 246, shop9 243,
  shop10 242 (the name comes from the open `Monster.txt`). `ShopDataLoad` (`Shop.cpp:186`) only reads
  `shop0`..`shop10` and `CGTalkRequestRecv` only opens shops < 11 (`ProtocolNpc.cpp:219`).
- **Bag:** who uses it (`ReadEventItemBags`, `Gamemain.cpp:1094`; the 14/11 box by level in
  `CGItemDropRequest`, `ProtocolItem.cpp`; `Event.cpp`; `gObjMonster.cpp`): `eventitembag` lucky box
  (level 0, from monster 43) and gold box (level 7); `2` monster 55 on death; `3` loaded but nothing
  opens it in 0.96.40; `4` Christmas star (1); `5` Fire Cracker (2) and Heart of Love (3); `6` gold
  medal (6); `7` silver medal (5); `8`..`12` Eldorado boxes (8..12).

Columns, as the GS reader has them: shop `type index level durability skill luck option`
(`CShop::LoadShopItem`; durability 0 = the item's maximum); bag `type index level skill luck option`
(`CItemBag::LoadItem`, no header row; the GS reads up to 100). Both read to the end of the file (the
`end` is skipped). The table shows the item name from the open `item(Kor).txt`.

**Add item** inserts the item chosen in the selector (searchable by name) after the selected row (or
at the end), with the rest zeroed; Duplicate, Delete and Undo work as on the other screens.

**Shop order.** `CShop::InsertItem` (`Shop.cpp:41`) puts the items in file order, each one at the
first free corner (top to bottom, left to right) of the 8x15 grid where it fits, using the width and
height from `item(Kor).txt`; what does not fit gets a warning in the GS and is left out. So the shop
screen shows the cell of each row (red: does not fit or the item does not exist), the drawn grid on
the right and "N of 120 cells occupied"; **Up** and **Down** swap the row with its neighbor (the values
and the end-of-line comment). The position uses the size from the items screen, with whatever is
edited there; the grid drawing uses the saved `item(Kor).txt`.

**3D items.** The shop grid draws each item as in the game inventory, with the ZoneEditor code
(`../editor/Render.cpp`, `Modelo.cpp` and `Dica.cpp`): the client model with the level, the +7/+9 and
excellent effect, the potion quantity and, with the mouse over it, the game tooltip in the interface
language (with no character: every requirement counts as met). Clicking an item selects the row and
vice versa. The "3D items, as in the game" switch (on the screen and in the File menu) is kept in
`ZoneTool.ini` (`[ZoneTool] Modo3D`). The models come from the client Data folder that has `Item\` and
`Player\Player.bmd`: the one in `[ZoneTool] PastaModelos`, if present, otherwise the `Client\Data` of
the pairs, otherwise found by walking up folders. Without it, or with an OpenGL or model error, the
grid falls back to simple mode (a rectangle with the name) and the log says why once. The `/idaevolta`
and `/script` modes do not use OpenGL.

## Exact round trip

Nothing is regenerated. In the txt, only the bytes of the tokens that changed are swapped (comments,
tabs, line endings and encoding stay); a new entry is a copy of the template row (without the
end-of-line comment) right after it; a deleted entry removes the line. In the `.bmd`, only the changed
records are re-encrypted and the checksum is only rebuilt if something changed. Opening and saving
without editing reproduces the files byte for byte (test below).

Details that matter:

- **Item.bmd:** the 0.97d client's `LoadItemBmd` compares the checksum the wrong way round (it only
  loads if the stored dword is DIFFERENT from the computed one). When saving, the dword that came
  stays as long as it still differs; if it coincides, the computed value with bit 0 flipped is
  written. The 2190 bytes after the checksum (in the repack file) are left as they are.
- **Skill.bmd, Filter.bmd, FilterName.bmd:** normal checksum, rebuilt.
- The repack **Text.bmd** has 299925 bytes (75 fewer than 1000 x 300): the size stays, unless text
  999 is edited.
- **Encoding:** server in CP949, client in CP1252 (the repack is in Spanish). File menu > Client /
  Server encoding changes only the display and the encoding of the edited text; bytes of entries that
  were not edited do not change. The repack `Monster.txt` has names in GB2312 (they show up broken in
  CP949: pick 936). A character that does not exist in the code page is refused.
- No GS txt is checked by checksum (the GS only checks `main.exe` through `CheckSum.dat`). On the
  client, only the four `.bmd` files above have a checksum, which ZoneTool rebuilds.

## What was left out

- `MonsterSetBase.txt`: sections with different columns per type (NPC, monster, area, event); left
  for the text editor.
- `commonserver.cfg`: dozens of keys with no client counterpart; the text editor is enough.
- Quest: only the header (NPC, name, start type, number of conditions and client requirements). The
  condition and requirement lines are not edited here.
- `CheckSum.dat`: it is the `main.exe` checksum (see `tools/checksum`).
- `SpiderInfo.bmd`, `.launcher_version` and `launcher.mtz`: leftovers of SpiderMu and the old
  launcher, nobody reads them (they were removed from the repack).
- `Local\Gate.bmd`: a copy the client does not read (it reads `Data\Gate.bmd`).

## Windowless test

```
ZoneTool.exe /idaevolta <GS Data folder> <Client\Data folder> <log>
ZoneTool.exe /script <GS Data folder> <Client\Data folder> <script> <log>
```

The first builds each file without editing and compares with the disk, then writes everything (forced,
with a backup) and compares again. The second applies a script (UTF-8, fields separated by TAB: `set`,
`sets`, `setc`, `dup`, `copia`, `apaga`, `desfaz`, `confere`, `grava` and, for shops and bags, `arquivo`,
`item`, `troca`; `!` before a command means it has to fail; see `Teste.cpp`) and saves: with a failed command
or a validation error nothing is written (exit code 1), and each file written is reread and compared. Both use the folders (the default files of each screen and every `shop*` and
`eventitembag*` in the folder). Always run them on copies; in Git Bash, put `MSYS_NO_PATHCONV=1`
before.

## Where the format comes from

At the top of `Dados.cpp`: file and function of the 0.97d client source (`Source/Client`,
`ZzzInfomation.cpp`, `CSQuest.cpp`, `structs.h`) and of the GS in this repository (`OpenItemScript`,
`LogSkillList`, `LoadQuestInfo`, `LoadAttr`, `LoadShopItem`, `CItemBag::LoadItem`, `Gamemain.cpp`)
for each field, with the offset and the width.

## Build

A separate CMake project. It also compiles the ZoneEditor controls (`../editor/Controles.cpp`,
`Itens.cpp`, `Render.cpp`, `Modelo.cpp`, `Dica.cpp`) and links `opengl32`. From `Source/MuServer`:

```
cmake -S tools/zonetool -B build/zonetool
cmake --build build/zonetool --config Release -- -m
```

Output in `build/zonetool/Release/ZoneTool.exe` (static runtime, no VC redistributable). The ready
exe is at `MuServer\tools\ZoneTool.exe`.

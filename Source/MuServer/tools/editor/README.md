# ZoneEditor

Editor for accounts, characters, inventory and chest, for a MU 0.97d server built with this GS
(GameServer 0.96.40) and the Spider EMU (JoinServer and DataServer over SQL Server), in a ZoneEmu-kit
window (`ui/zoneui`). The interface is in English, Portuguese, Spanish and Vietnamese (language button
at the top; the choice is saved in `ZoneUi.ini` next to the exe).

## Usage

Put `ZoneEditor.exe` in the server folder (`MuServer\`) and open it. It walks up to 4 folders looking for:

- `EMU\config.xml`: the database (`<DataBase>`: `Host`, `User`, `Pass`, `DB`) and the `<JoinServer><MD5>`;
- `Data\lang\kor\item(Kor).txt`: name, size and durability of each item (CP949, read like the GS
  `OpenItemScript`). Without it the editor still works, with items shown as "group/index" and 1x1.

Without the `config.xml`, or if the connection fails, the connection dialog opens (server, database,
user and password, or Windows authentication). The password stays in memory only. ODBC tries, in this
order, "ODBC Driver 18 for SQL Server", "ODBC Driver 17 for SQL Server", "SQL Server Native Client 11.0"
and "SQL Server".

Screens (sidebar):

- **Accounts:** search by account or e-mail; create an account, change the e-mail, personal number
  (`sno__numb`) and password, ban and unban (`bloc_code`), delete the account (characters,
  `AccountCharacter`, chest and `MEMB_STAT`; it asks for the account name to be typed). Cards with totals.
- **Characters:** those of the chosen account, or search by name across the whole database. Level,
  class, points, experience, stats, zen, map and position, PK and the three `CtlCode` flags the GS
  uses (0x01 blocked, 0x02 items locked, 0x08 GM). Move to Lorencia, clear PK, delete.
- **Inventory** and **Chest:** the drawn grid (12 equipment slots + 8x8, or 8x15); hovering the mouse
  shows the item; click selects; drag moves (with validation). Item panel: group and item (with
  search), level, option, durability, skill, luck and the 6 excellent bits with the name of the effect
  according to the type. New item (in the clicked empty slot or in the first one that fits), duplicate,
  remove, copy between inventory and chest (with a new serial), clear. Zen; in the chest, also the
  password (`pw`, 0 = no password). Export and Restore/import the blob to a file.

## 3D items (as in the game)

With the 0.97d client folder at hand, the inventory and the chest show each item the way the client
does: the 3D model (`.bmd`) in the pose, angle and scale of the game's inventory, with the level glow
(+7 to +11) and the excellent glow, and the game's background for the cells and the equipment slots
(empty, occupied, under the mouse, invalid target while dragging). The equipment layout is the
client's. Hovering the mouse shows the game's tooltip: the same lines, order, colors and calculations
as the client (damage, defense, requirements computed the client's way, classes, skill, luck, option,
excellent). In the inventory the requirements are checked against the character. The tooltip texts
are the editor's own (EN, PT, ES, VI, following the language button), and the item name comes from
the server's `item(Kor).txt`.

- The client folder is found by walking up to 4 folders (`Client\Data`, with the exe in `MuServer\`) or
  chosen in **File > Client folder**; it is stored in `ZoneEditor.ini` next to the exe
  (`PastaCliente`). It accepts the `Client` folder (with `Data` inside) or `Data` itself.
- **File > Items in 3D** (or the checkbox on the grid) turns it on and off. The simple mode (a
  rectangle with name and +level) is the previous one, for slow PCs. It is also stored in
  `ZoneEditor.ini` (`Modo3D`).
- Without the client folder, or if a model does not load, that item (or everything) is drawn in simple
  mode and the log says why, once.
- The drawing uses Windows' OpenGL 1.1 on an off-screen bitmap (no window, no driver), on its own
  thread, with an image cache: the grid appears in simple mode and each item switches to 3D when it is
  ready.
- What is static (the game animates it): the item's spin under the mouse, the excellent and chrome
  pulse, and the particle effects of some items (3rd-tier wings, horns, Chaos/Kundun...).

Where each part comes from in the client source is at the top of `Modelo.cpp`, `Render.cpp` and
`Dica.cpp`.

## Safety

- Nothing is saved without Save (or Ctrl+S). A screen with a pending change is marked in the sidebar,
  and the editor asks before switching screen, account or character, or closing.
- With the account online (`MEMB_STAT.ConnectStat = 1`), character, inventory and chest are not saved:
  the GameServer keeps the character in memory and rewrites it on exit. Account data (e-mail,
  password, ban) can be saved after confirmation.
- Before writing `Inventory` or `Items`, the blob in the database goes to `backup\` next to the exe
  (one file per save); if the database changed after the editor read it, the editor asks before
  overwriting. After saving, it reads back and compares byte by byte.
- Before saving, the grid is validated: no overlapping or out-of-grid items, equipment in the right
  slot, blob with the exact size of the column (760 or 1200 bytes).
- A record in the old format (`DbVersion` 0, 7 bytes per item) is shown read-only.
- Every save goes to the window log and to `ZoneEditor.log` next to the exe (date, account,
  character and what changed; never passwords).
- Every query is parameterized; typed text never enters the SQL.

With MD5 turned on in the JoinServer `config.xml`, creating accounts and changing passwords are
disabled: the JoinServer compares the password with an MD5 hash using its own key
(`servers/spider-emu/Libs/WzaTool/MD5.cpp`) read as a 16-byte binary, and the schema's `memb__pwd`
column is `varchar(10)`.

## Where the format comes from

The 10-byte format of each item, the sizes, the equipment rules, the maximum durability, the limits
and the excellent names were taken from the GS source in this repository; the comment at the top of
`Itens.cpp` gives the file and function of each rule.

## Build

A separate project, outside the GS build (static runtime, no VC redistributable needed). From
`Source/MuServer`:

```
cmake -S tools/editor -B build/editor -A Win32
cmake --build build/editor --config Release
```

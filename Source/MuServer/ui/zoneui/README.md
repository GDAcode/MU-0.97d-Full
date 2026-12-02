# zoneui: window kit for MU servers (Win32)

zoneui is a C++ Win32 UI library that replaces the look of an existing server window
(GameServer, DataServer, JoinServer, ConnectServer from any emulator) with a modern, dark
window, without touching the server logic:

- sidebar with the brand, the server list (with subitems and on/off state) and a footer;
- header with a dot grid and parallelograms, title, subtitle and action buttons (command or submenu);
- up to 4 cards with a value, a mono highlight and a sparkline;
- log with search, filters (All, Errors, Warnings), colors and icons per kind, mouse and keyboard
  selection, copy (Ctrl+C, Ctrl+A, context menu) and the "Go to end" button;
- dark menu bar and drawn dropdown menu (submenus, keyboard, mnemonics, checked and disabled
  items), built from the window's own `HMENU`;
- drawn About, a strip for legacy code that paints with `TextOut`, embedded fonts and icon;
- (version 3) host area: the middle of the window for the program's own controls, with the log in a
  strip at the bottom, and sidebar items that send a command (navigation between screens).

GDI+ draws what needs antialiasing (corners, symbol, log icons, sparkline); GDI draws the text
(ClearType) and the fills. Everything goes into an off-screen buffer, copied in `WM_PAINT`: the window
does not flicker. Colors, brand, symbol, icon, fonts and texts are configurable (theme and texts, below);
the default is the ZoneEmu look.

Start with `exemplo/`: a "fake GameServer" that builds on its own and shows everything working.

## Requirements

- Visual Studio 2022 (toolset v143) or newer, C++14.
- Win32 (x86) or x64. Windows 7 or newer; the dark title bar needs Windows 10 1903+
  (the title bar color, Windows 11). Without that, the window works the same.
- GDI+ (`gdiplus.lib`) and `ole32.lib`: both come in through the `#pragma comment` in `zoneui.cpp`.
- MBCS or Unicode project: zoneui only calls the Windows `W` functions and takes text as `wchar_t`.
- `/MT` or `/MD`: either one, zoneui follows the project it goes into.

## What is in the kit

| File | What it is |
|---|---|
| `zoneui.h` | The API (commented in the header itself) |
| `zoneui.cpp` | The implementation, in a single file |
| `zoneui_res.h`, `zoneui.rc2` | The fonts as RCDATA, to include in the exe's `.rc` |
| `zoneui.cmake` | The `zoneui` target for CMake projects |
| `fonts/` | The TTFs and the `OFL.txt` of each family |
| `res/zoneemu.ico` | ZoneEmu icon (16, 32, 48 and 256 px) |
| `res/simbolo_PRINCIPAL.png` | The ZoneEmu symbol as PNG (192 px, transparent background) |
| `exemplo/` | The example program (`main.cpp`, `exemplo.rc`, `CMakeLists.txt`, `exemplo.vcxproj`) |
| `NOTICE.md` | Copyright and licenses |

## Integrating into a CMake project

1. Copy the `zoneui/` folder into the project (e.g. `ui/zoneui/`).
2. In `CMakeLists.txt`:

   ```cmake
   include(${CMAKE_CURRENT_SOURCE_DIR}/ui/zoneui/zoneui.cmake)
   target_link_libraries(MeuServidor PRIVATE zoneui)
   ```

   Linking already adds the zoneui folder to the C++ and `.rc` include paths. If the server builds with `/MT`
   and CMake is not controlling the runtime, do `set(ZUI_STATIC_RUNTIME ON)` before the `include`.
3. At the end of the exe's `.rc`: `#include "zoneui.rc2"`. For the ZoneEmu icon:
   `IDI_MEUICONE ICON "res\\zoneemu.ico"` (rc finds it through the zoneui folder in the include path).
4. In the code, the cycle below.

## Integrating into a `.vcxproj` (without CMake)

`exemplo/exemplo.vcxproj` is the model. In the server project:

1. Add `zoneui.cpp` as `ClCompile` (path relative to the `.vcxproj`). If the project uses a
   precompiled header (`stdafx.h`, `pch.h`), set **that file** to
   `<PrecompiledHeader>NotUsing</PrecompiledHeader>` (File Properties > C/C++ >
   Precompiled Headers > Not Using). Without it the compiler stops at "expected #include stdafx.h".
2. Put the zoneui folder in `AdditionalIncludeDirectories` of `ClCompile` **and** of
   `ResourceCompile`.
3. At the end of the `.rc`: `#include "zoneui.rc2"` (and, if you want, the `res\\zoneemu.ico` icon).
4. `gdiplus.lib` and `ole32.lib` come in through `#pragma comment`; if the project disables the default
   libraries, put both in `AdditionalDependencies`.
5. The files are UTF-8 with BOM. MSVC reads the BOM by itself; `/utf-8` is not required.
6. Old toolset (v100/v120, VS2010-2013): not tested. zoneui uses only C++14 with nothing
   exotic, but the kit was only checked on v143.

## The cycle

```cpp
#include "zoneui.h"

ZuiWindow *g_zui;

// 1. After CreateWindow, before ShowWindow:
if( ZuiInit(hInstance) )                     // GDI+ and the embedded fonts (RCDATA from zoneui.rc2)
{
    ZuiConfig cfg;
    ZuiConfigDefaults(&cfg);
    cfg.navCaption    = L"4 SERVERS";
    cfg.subtitle      = L"GameServer · port 55901";
    cfg.initialWidth  = 1280;
    cfg.initialHeight = 800;
    g_zui = ZuiAttach(hWnd, &cfg);           // the window's HMENU becomes the drawn menu bar
}

// 2. At the start of the WndProc:
LRESULT r;
if( ZuiHandleMessage(g_zui, hWnd, msg, wParam, lParam, &r) ) return r;
// ... the rest of the usual WndProc (WM_COMMAND, WM_TIMER, WM_CLOSE...) ...

// 3. In the timer the server already has (e.g. 1 s):
ZuiSetServers(g_zui, items, n);
ZuiSetCards(g_zui, cards, 3);
ZuiSetFooter(g_zui, L"GameServer up for", L"01:02:03", L"CPU 3% · 24 MB");
ZuiInvalidate(g_zui);                        // redraws on the next WM_PAINT

// 4. On exit (after the message loop), optional:
ZuiShutdown();
```

With `g_zui == NULL` (ZuiInit failed, or the new UI turned off), all `Zui*` functions accept the
NULL and do nothing: the server carries on with the old window. It is a good way to put the new UI behind
a build switch or a configuration switch.

`ZuiHandleMessage` only consumes what belongs to the screen: painting, mouse, resizing, minimum size, Tab,
search and log keyboard, `Ctrl+F`, `Alt`+menu letter. `WM_COMMAND`, `WM_TIMER`, `WM_CLOSE`,
`WM_DESTROY` and the function keys go on to the host's WndProc.

## Plugging in the log the emulator already has

The emulator already has a log function (`LogAdd`, `LogAddTD`, `LogAddC`, `CLog::Output`...) that
writes to the file and paints on the window. Do not change the callers: add one line inside it:

```cpp
void LogAddC(int color, const char *fmt, ...)
{
    char buf[512];
    // ... format, write to the file as always ...
    int kind = color == LOG_RED ? ZUI_LOG_ERROR : color == LOG_YELLOW ? ZUI_LOG_WARNING :
               color == LOG_BLUE ? ZUI_LOG_EVENT : ZUI_LOG_NORMAL;
    ZuiLogAddA(g_zui, kind, NULL, buf, CP_ACP);   // 949 for a Korean log
}
```

And turn off the old log painting on the window (the line-by-line `TextOut`), otherwise it paints on top.
If the log is written from another thread, keep the lines in a locked buffer and pass them to zoneui in
the window timer: zoneui is not thread-safe.

Old code that paints something else with `GetDC(hWnd)` + `TextOut` (e.g. an object counter)
can receive the HWND from `ZuiCreateLegacyStrip`: the text comes out in a strip at the bottom of the log, with the theme
font and colors. Call `ZuiLegacyStripClear` before each paint.

## API reference

Everything in `zoneui.h`. Text is always UTF-16, copied internally (the caller can free the buffer).

| Function | What it does |
|---|---|
| `ZuiInit(hInst)` / `ZuiShutdown()` | Starts and stops GDI+ and the embedded fonts (process-only, `AddFontMemResourceEx`). |
| `ZuiThemeDefaults`, `ZuiSetTheme`, `ZuiGetTheme` | The theme (below). |
| `ZuiStringsDefaults`, `ZuiSetStrings` | The interface texts (below). |
| `ZuiConfigDefaults(&cfg)`, `ZuiAttach(hWnd, &cfg)` | Hooks up the already created window. `cfg`: brand (NULL: the theme's), list caption, title, subtitle, log title, `detachMenu`, minimum size, width at which the sidebar collapses, initial size. |
| `ZuiHandleMessage(...)` | At the start of the WndProc. |
| `ZuiInvalidate(w)` | Redraws (asynchronous). |
| `ZuiSetTitle`, `ZuiSetSubtitle` | Large title and the line above it. |
| `ZuiSetServers(w, items, n)` | The sidebar. Each item: name, status text, `ZUI_STATE_ON/OFF/NONE`, level (0 server, 1 subitem), whether it is the current window, and `wndClass`/`wndTitle` of the window to bring to front on click (`FindWindow`) or, in version 3, `cmd` (the click sends `WM_COMMAND(cmd)` to the window itself). |
| `ZuiSetCards(w, cards, n)` | Up to 4 cards: label, value, mono highlight, `smallValue` (text instead of a number), sparkline. The sparkline shows when the card is at least 250 px wide. |
| `ZuiSetActions(w, acts, n)` | Header buttons: `cmd` (sends `WM_COMMAND`) or `popup` (opens the submenu in the drawn menu); one `primary`. |
| `ZuiSetFooter(w, label, value, line2)` | Sidebar footer card. |
| `ZuiSetMenu`, `ZuiGetMenu` | Replaces or reads the drawn bar's menu. |
| `ZuiLogAdd`, `ZuiLogAddA` | One log line (time NULL: now), `ZUI_LOG_NORMAL/ERROR/WARNING/EVENT`. Keeps the last `ZUI_LOG_MAX` (5,000). |
| `ZuiLogClear`, `ZuiLogSetNotice` | Clears; replaces the list with a notice (NULL restores it). |
| `ZuiCreateLegacyStrip`, `ZuiLegacyStripClear`, `ZuiLegacyStripSetPlaceholder` | The strip for legacy painting. |
| `ZuiSetContent(w, mode, logHeight)` | (version 3) `ZUI_CONTENT_HOST`: the middle of the window belongs to the host and the log moves to a strip `logHeight` px tall (0: no log). `ZUI_CONTENT_DEFAULT` goes back to the cards and log. |
| `ZuiGetContentRect(w, &rc)`, `ZuiSetContentCallback(w, cb, ctx)` | (version 3) The host area rectangle, in client coordinates, and the notice on each change (size, collapsed sidebar, cards, menu). |
| `ZuiShowAbout(owner, &info)` | Drawn About, modal and centered on the owner: title, copyright lines and credits in two columns. Enter, Esc, space, OK or a click outside close it; Ctrl+C copies. |

In the log, zoneui's own: click selects, Shift+click extends, Ctrl+click toggles, dragging
selects (scrolling at the edges); with focus on the log, Ctrl+C copies, Ctrl+A selects what is visible, arrows
move, PgUp/PgDn/Home/End scroll, Esc clears; right-click or the menu key open the context
menu. The clipboard gets `HH:MM:SS text` per line (CRLF, `CF_UNICODETEXT`). With a selection or with the
view scrolled up, the list does not move by itself.

Below `cfg.collapseBelow` px of width (1040 by default), the sidebar collapses to 64 px
(abbreviation and state of each server). Tab goes through servers, menus, buttons, search and filters, with a
focus ring; Enter or space activates. State is never color only: on/off in writing, filled dot or ring,
a differently shaped icon for each line kind.

## Host area (version 3)

For a program that is not just a log (an editor, a tool), the main area can belong to the host:

```cpp
ZuiSetContent(g_zui, ZUI_CONTENT_HOST, 160);       // log in a 160 px strip at the bottom
ZuiSetContentCallback(g_zui, OnArea, NULL);         // called right away with the current rectangle

void OnArea(ZuiWindow *w, const RECT *rc, void *ctx)
{
    MoveWindow(g_painel, rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top, TRUE);
}
```

zoneui paints the background and the top (and the cards, if any); the host puts child windows in the
rectangle (the window has `WS_CLIPCHILDREN`, so they stay on top). The keyboard of the children belongs
to the host: in the message loop, `IsDialogMessage(hWnd, &msg)` when focus is on a child gives Tab
between the fields. In this mode the cursor over a child is the child's own (zoneui only changes the
cursor over its own window).

To navigate between screens from the sidebar, each item carries `cmd` (the `WM_COMMAND` ID) and the
current screen's item goes with `current = TRUE`. `tools/editor` (ZoneEditor) uses both.

## Theme

The theme applies to the whole process (all windows, the menu and the About). Call it before
`ZuiAttach`, or after: open windows repaint with the new theme.

```cpp
ZuiTheme t;
ZuiThemeDefaults(&t);              // the ZoneEmu look
t.brandLeft   = L"Mu";             // in white
t.brandRight  = L"Brasil";         // in the brandAccent color
t.sidebar     = RGB(0x0B, 0x4D, 0x3A);
t.accent      = RGB(0x3F, 0xC9, 0x8A);
t.brandAccent = RGB(0x7D, 0xE3, 0xB4);
ZuiSetTheme(&t);                   // copies everything
```

Color groups (the names and default values are commented in `zoneui.h`):

- **Sidebar (Marine `#083575`)**: `sidebar`, `sideActive`, `sideHover`, `sideCard`,
  `sideText`, `sideMuted`, `sideCardText`, `sideLine`, `brandAccent`, `textStrong`.
- **Main area (Grafite `#1B1F28`) and surfaces**: `bg`, `dot`, `border`, `shape`, `card`,
  `cardHover`, `cardBorder`, `btnBorder`, `btnBorderHot`, `logBg`, `scroll`.
- **Azul (`#4894EF`)**: `accent`, `accentHover`, `primaryText`, `pillOnBg`, `pillOnText`.
- **Text**: `text`, `subtext`, `time`, `logText`.
- **States**: `error`, `warning` (also the "off"), `event`, `okText`, `okDot`.

Keep text contrast at least 4.5:1 against the background.

**Symbol** (`symbolKind`):

- `ZUI_SYMBOL_VECTOR` (default): polygons in the `symbolColor` color. `symbolPolys = NULL` is the
  ZoneDev symbol; for another one, pass quadrilaterals (8 floats each: x0,y0 .. x3,y3), `symbolPolyCount` and the
  `symbolBoxW` x `symbolBoxH` box.
- `ZUI_SYMBOL_IMAGE`: a PNG (or JPG, BMP, GIF) from the host, from a resource (`symbolResInst`,
  `symbolResName` = `MAKEINTRESOURCEW(id)` or name, `symbolResType`; NULL = `RT_RCDATA`) or from a
  file (`symbolFile`). Scaled without distortion; use a transparent background.
- `ZUI_SYMBOL_NONE`: only the brand text (with the sidebar collapsed, the initials).

**Icon**: `icon` and `iconSmall` (HICON) go through `WM_SETICON` in `ZuiAttach`; NULL keeps the window
class icon. The exe icon in Explorer is the one from the `.rc` (`res/zoneemu.ico` or yours).

**Others**: `headerShapes` (the parallelograms of the header and the About), `fontBrand`, `fontUi`,
`fontUiSemibold`, `fontMono`, `fontCjk` (GDI family name; NULL = the embedded ones, and Malgun
Gothic for Hangul/CJK in the log).

## Languages

The interface comes in four languages: English (the default), Portuguese, Spanish and Vietnamese. Each window
has, to the right of the header buttons, a button with the language code (EN, PT, ES, VI) that opens the list
and switches on the spot. The choice is stored in `ZoneUi.ini`, next to the exe:

```ini
[ZoneUi]
Language=en
```

`ZuiInit` reads that file; without it, English. Only the interface changes: the log lines are whatever the
server writes. `ZuiConfig.showLanguage = FALSE` hides the button.

The library texts (default title, filters, search, context menu, About) already come in all four.
The host's go through `ZuiTr`, and the host menus are registered once:

```cpp
cards[0].label = ZuiTr(L"Players online", L"Jogadores online", L"Jugadores en línea", L"Người chơi trực tuyến");

ZuiMenuTrPopup(IDM_EXIT, L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");   // the submenu that has IDM_EXIT
ZuiMenuTr(IDM_EXIT,      L"E&xit", L"&Sair",    L"&Salir",   L"&Thoát");

ZuiSetLanguageCallback(OnLanguage, NULL);   // redoes what is not passed again on each timer
```

What the host passes on each timer (cards, footer, sidebar) comes out in the new language by itself. What
it passes only once (title with `ZuiSetTitle`, caption with `ZuiSetNavCaption`, buttons with
`ZuiSetActions`, the legacy strip) has to be redone in the callback. IDs `0xEF00` to `0xEF03` belong to the
language menu: `ZuiHandleMessage` handles those `WM_COMMAND`, and they do not reach the host.

To change a library text, `ZuiSetStrings` still works:

```cpp
ZuiStrings s;
ZuiStringsDefaults(&s);                 // the current language's ones
s.searchPlaceholder = L"Search the log";
s.filterErrors      = L"Errors %d";     // the "%d" becomes the number
ZuiSetStrings(&s);                      // NULL field = the language default
```

The `%d` is replaced by the number through simple substitution (it is not `printf`): a badly translated text
does not bring the server down. A language switch resets these texts to the new language default.

The brand font (Poppins) lacks the Vietnamese accents; it only draws the brand and the About
title, which are not translated. The rest (IBM Plex Sans and JetBrains Mono) has them.

## Pitfalls

- **`WM_TIMER` swallowed by the host.** Many emulators handle every `WM_TIMER` and return without
  calling `DefWindowProc`. zoneui's timers (selection drag, copy notice) use `TIMERPROC`
  and do not go through the WndProc, so nothing is lost. The reverse also holds: the host timer is not
  touched. That is where the `ZuiSet*` + `ZuiInvalidate` calls go.
- **`TIMERPROC` and modal loop.** The dropdown menu and the About run their own modal loop, like
  `TrackPopupMenu`: they dispatch the other messages, so the server's timers and network
  keep running while the menu is open. Do not call `ZuiShowAbout` from inside a `TIMERPROC`.
- **`WM_INITMENUPOPUP`.** zoneui sends `WM_INITMENUPOPUP` (and `WM_INITMENU`, `WM_ENTERMENULOOP`,
  `WM_EXITMENULOOP`, `WM_UNINITMENUPOPUP`) before opening each submenu, like Windows: checking and
  disabling items there works the same. But, with `detachMenu`, `GetMenu(hWnd)` starts returning NULL:
  code that does `CheckMenuItem(GetMenu(hWnd), ...)` must use `ZuiGetMenu(g_zui)`.
- **Command ID 0.** Works (some emulators have Exit or About at ID 0).
- **Close confirmation box.** zoneui does not replace the `MessageBox` from `WM_CLOSE`: it stays the
  system one (`#32770`). This is on purpose: automation scripts that answer that box keep
  working.
- **DPI.** Measurements are in pixels, designed for 100%. With the exe lacking a DPI manifest (the norm
  for emulators), Windows scales the whole window at 125% or 150% and everything stays proportional (a bit
  less sharp). If the exe declares itself DPI-aware, the window ends up small on 150% screens.
- **Fonts.** Without `zoneui.rc2` in the `.rc`, zoneui works with Segoe UI and Consolas (the look
  changes a bit). The font IDs are `0x5A10..0x5A13`; if they clash with the project's, redefine them
  in `zoneui_res.h` (or in the project) before including.
- **Window class and title.** zoneui changes neither. Tools that find the
  server through `FindWindow` keep finding it; the sidebar uses the same mechanism to bring
  another window to front.
- **`WS_CLIPCHILDREN`.** `ZuiAttach` turns this style on in the window (for the legacy strip). If the
  server creates its own child windows (an `EDIT`, a `LISTBOX`), they stay on top of the drawing:
  hide them with the new UI.
- **Threads.** Everything on the window thread. Log from another thread: locked buffer, flushed in the timer.

## Fonts

Embedded in the exe as RCDATA and registered only in the process (nothing is installed in Windows). The three
families are SIL Open Font License 1.1; the files were not modified.

| File | Family (GDI name) | Source |
|---|---|---|
| `fonts/poppins/Poppins-SemiBold.ttf` | Poppins SemiBold, v4.004 | [google/fonts](https://github.com/google/fonts/tree/main/ofl/poppins) `ofl/poppins/` |
| `fonts/ibmplexsans/IBMPlexSans-Regular.ttf` | IBM Plex Sans, v3.006 | [IBM/plex](https://github.com/IBM/plex) `packages/plex-sans/fonts/complete/ttf/` |
| `fonts/ibmplexsans/IBMPlexSans-SemiBold.ttf` | IBM Plex Sans SmBld, v3.006 | [IBM/plex](https://github.com/IBM/plex) `packages/plex-sans/fonts/complete/ttf/` |
| `fonts/jetbrainsmono/JetBrainsMono-Regular.ttf` | JetBrains Mono, v2.305 | [JetBrains/JetBrainsMono](https://github.com/JetBrains/JetBrainsMono) `fonts/ttf/` |

In google/fonts, IBM Plex Sans and JetBrains Mono only exist as variable fonts, and GDI does not
pick the weight of a variable font loaded from memory; that is why the static TTFs come from the authors'
repositories. Hangul and CJK in the log are drawn with the Windows Malgun Gothic (the embedded fonts
do not have those glyphs).

## The example

```
cd exemplo
cmake -S . -B build -A Win32
cmake --build build --config Release
build\Release\exemplo.exe
```

Or open `exemplo\exemplo.vcxproj` in Visual Studio 2022. The "fake GameServer" has a menu
(File, Server with a submenu and checkable items, Theme, Help), a 1 s timer that changes the numbers,
a log with lines of the four kinds (including one in Korean, CP949), cards with sparklines, servers
with subitems in the sidebar, header buttons, the legacy strip and About. The Theme menu switches, live, between
ZoneEmu, a green theme with the PNG symbol and a wine one without a symbol, and between Portuguese and English.
From the command line: `exemplo.exe --tema=verde --idioma=en`.

## License

Copyright (C) 2026 ZoneDev. All rights reserved. For internal use by the ZoneDev team only; do not redistribute outside of it.

The fonts follow the SIL Open Font License 1.1 (each family's `OFL.txt` ships with them). Details in
`NOTICE.md`.

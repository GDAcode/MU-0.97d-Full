// Custom.h - switches of the customs. NOT from the binary.
//
// The faithful port is frozen in the tag fiel-97d. Customs enter here, few and on request of the user
// (decision of 2026-11-30). At each point of a ported function: `#ifdef CUSTOM_... / #else <the
// original> / #endif`, with the comment `CUSTOM (CUSTOM_...)` giving the address in the binary. The
// original path is never removed: with every switch off, the build is the faithful port.
#pragma once

// Texture range of the items above the original table - what SpiderMu's Tex.dll does.
//
// The item models and textures of the SpiderMu Data use more textures than the 0.97d range holds: they
// go past index 0x2BC and are reopened by OpenSkills (0x2BC) and by the map load (0x2EE), so wings,
// books and potions are drawn with skill or terrain textures. The original main.exe only works with this
// Data because Tex.dll moves the range. Brought from SpdMu97x (SPD_TEX_RANGE).
//   - the Bitmaps table gains CUSTOM_TEX_EXTRA (0x200) entries after the 0x5AA original ones;
//   - OpenItemTextures (0x00503BF0, called from 0x0050BCE0): the next free index (TextureIndex,
//     0x088A3428) becomes 0x5AA before the body; the game's release loops (up to MAX_BITMAPS) never
//     reach there, so nobody reopens those textures;
//   - FindTextureByName (0x00500BC0): a second search over the extra entries, so the models loaded
//     afterwards (skills, map) still reuse the item textures with the same name.
#define CUSTOM_TEX_RANGE
#define CUSTOM_TEX_EXTRA        0x200

// Minimizing in window mode (DEV_WINDOW_MODE). The original closes itself when minimized or inactive; window
// mode swallows that close, and what the original did on the way to it is left behind. Three fixes, brought
// from SpdMu97x (FIX_MINIMIZED_LOADING_WORLD, FIX_MINIMIZED_KILL_GL, FIX_INACTIVE_WINDOW_GRAB):
//
//   CUSTOM_FIX_MINIMIZED_LOADING_WORLD - black or frozen screen after minimizing.
//   - WinMain loop (0x00420834): each idle pass adds 1 to g_iNoMouseTime, reset only while the window is
//     not minimized. Minimized, nothing is drawn and the loop spins thousands of times per second: in well
//     under a second it reaches the branch that warns the server (SendHackingChecked(1), once), turns on
//     WINDOWMINIMIZED_TIMER and writes LoadingWorld = 0x7452FD (7.6 million). In the original the timer then
//     closed the client; in window mode the client survives with LoadingWorld poisoned: RenderMainScene
//     returns without drawing and the interface ignores input while LoadingWorld > 30, and it only goes
//     down by 1 per frame - days.
//   - the fix only skips the LoadingWorld write; the server warning and the timer stay as in the original.
//
//   CUSTOM_FIX_MINIMIZED_KILL_GL - black or frozen screen after minimizing, part 2.
//   - while inactive, the WinMain loop calls SetForegroundWindow / SetFocus on every pass; with the window
//     minimized this ACTIVATES it without restoring it (g_bWndActive = true). Active and minimized, the loop
//     no longer resets g_iNoMouseTime and SceneDispatch runs: at its end, g_iNoMouseTime > 31 sends
//     SendHackingChecked(2) and calls KillGLWindowEx (0x005237B5), which destroys the OpenGL context and
//     the text DC. The original closed the client right after; window mode keeps it open, without a context.
//   - the fix skips that test while the window is minimized. Restored it never fires anyway (the loop
//     resets the counter first), so nothing else changes.
//
//   CUSTOM_FIX_INACTIVE_WINDOW_GRAB - the window comes back by itself the first two times it is minimized.
//   - WinMain loop, inactive branch: on every pass the original calls SetForegroundWindow + SetFocus
//     (0x00420FE6 / 0x00420FF3), and the first two times it minimizes and maximizes the window (0x0042142A /
//     0x00421516; in window mode: SW_SHOWNA + SW_RESTORE). In fullscreen this pulled the game back to the
//     front; in window mode it restores the window the player just minimized, tries to steal the focus
//     from the program the player switched to, and would undo the tray (CUSTOM_TRAY_MODE).
//   - the fix drops those window calls; the inactivity counter, the flag and the timer stay.
#define CUSTOM_FIX_MINIMIZED_LOADING_WORLD
#define CUSTOM_FIX_MINIMIZED_KILL_GL
#define CUSTOM_FIX_INACTIVE_WINDOW_GRAB

// Tray mode, modelled on the Kayito client's TrayMode - src/Custom/TrayMode.cpp. Brought from SpdMu97x
// (SPD_TRAY_MODE).
//   - WndProcWz, 0x00414190 (start): F12 with the window focused hides it and adds the tray icon (balloon
//     "I'm Here"); a left click on the icon shows it again. Kayito sees the F12 through a global keyboard
//     hook; here it is the window's own WM_KEYDOWN.
//   - needs CUSTOM_FIX_INACTIVE_WINDOW_GRAB: without it the inactive branch of the WinMain loop pulls the
//     hidden window back.
#define CUSTOM_TRAY_MODE

// The game keeps running in the background. Brought from SpdMu97x (SPD_BACKGROUND_RUN).
//   - WinMain loop (the `if (g_bWndActive) SceneDispatch` after the idle counters, JE at 0x00420FCA over the
//     CALL at 0x00420FD2): the original only runs the frame - movement, attacks, skills, monsters and
//     drawing - with the window active, so a character left leveling froze as soon as the player switched
//     to another program, minimized or sent the game to the tray. Here SceneDispatch also runs while
//     inactive; the rest of the inactive branch is unchanged.
//   - input stays blocked: WndProcWz ignores mouse and keyboard messages while inactive, and the keys read
//     with GetAsyncKeyState come back "up" out of focus (CUSTOM_KEY_FOCUS, which this switch requires).
//   - needs CUSTOM_FIX_MINIMIZED_KILL_GL: with the frame running minimized, the original's idle-mouse test
//     at the end of SceneDispatch would destroy the OpenGL context.
#define CUSTOM_BACKGROUND_RUN

// Keyboard only with the game in the foreground - src/Custom/KeyFocus.cpp. What SpiderMu's Version.dll does
// by swapping the IAT slot 0x0054D368 (user32!GetAsyncKeyState); brought from SpdMu97x (SPD_KEY_FOCUS).
//   - the game keys do not arrive by message: the client reads the PHYSICAL keyboard with GetAsyncKeyState,
//     with or without focus. With the frame running in the background (CUSTOM_BACKGROUND_RUN) it would obey
//     what the player types in another program.
//   - every GetAsyncKeyState of the ported functions goes through KeyFocusGetAsyncKeyState, which returns 0
//     ("key released") if the game window is not the foreground one or is minimized. As the DLL swaps one
//     slot for all callers, here it is one macro for all callers (KeyFocus.h, included by stdafx.h), instead
//     of an #ifdef at each of the 54 calls.
#define CUSTOM_KEY_FOCUS

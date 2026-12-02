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

// Attack / spell that never lands with high agility.
//   - AttackStage (0x00447AD0, default case): the strike of a normal attack or spell (the effect, and with
//     it the damage packets) fires when the action reaches AnimationFrame >= 5; otherwise only when AttackTime
//     counts 15 ticks (600 ms). SetAttackSpeed (0x00443000) has no cap: with high Dexterity (32767 ->
//     MagicSpeed 2184 on the wizard) the action advances ~4.6 frames per 40 ms tick, goes from below 5 straight
//     past its end and the hero is back to idle before AttackStage sees frame 5. Holding the button, each new
//     cast resets AttackTime to 1, so nothing comes out until the button is released. Original behavior.
//   - the fix, in MoveCharacter (0x00448940) where the ended action goes to SetPlayerStop: if an attack / spell action
//     (0x22..0x5B) ended with the strike still pending, AttackTime goes to 15 and the strike fires on that
//     tick. Only for the skills of the default case of AttackStage (outside 0x2B..0x37, which time their
//     own effects). The animation keeps the real speed.
//   - at that speed the client sends one C1 1E every ~80 ms: the GS 0.96.40 only accepts it with
//     IsIgnorePacketHackDetect = 0 and IsKickDetecHackCountLimit = 0 in commonserver.cfg (its floor is 200 ms).
#define CUSTOM_FIX_ATTACK_FRAME_SKIP

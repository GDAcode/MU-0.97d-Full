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

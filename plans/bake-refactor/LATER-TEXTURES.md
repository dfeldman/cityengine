# Textures: possible later work

Written 30 December 2026. The owner: the way it is now works, so it stays for now; these are kept as ideas. None belongs to BAKE-REFACTOR.

## As it is
- Originals: JPG (photos, scans), WebP (painted sheets, statues as the game reads them), PNG (some sheets, clothes), KTX2 in many statue originals (statues-webp turns those into WebP).
- For the graphics card: ASTC where it can (phones, Apple Silicon), else BC1, or BC3 with transparency (PCs), else plain RGBA8. ASTC 4x4 as a rule; 8x8 for walls, roads, rocks and shop rooms (in the app walls and roads only at the phone's settings); scanned surfaces 6x6 for colour and 4x4 for relief, on a PC BC1 and BC7.
- The web gets both, packed by `web-textures` and `surface-textures`. The app packs on the device at first use and keeps the result (port/godot/src/tex_compress.h, port/engine/src/materials.inl).

## Ideas, the first two first
1. **A better setting of the ASTC encoder in the bake.** port/engine/src/image.cpp uses ASTCENC_PRE_FASTEST everywhere. Same size, better pictures; only the bake takes longer. The device should keep the fast one, so the setting has to become a parameter. All ASTC files then change: look at some side by side.
2. **Statues kept packed.** port/engine/src/gltf.cpp (texOf) unpacks and packs a model's picture at every load, in the browser too, and keeps nothing.
3. **Textures packed ahead for the apps.** Saves time, heat and battery at the first ride; the download grows, as ASTC is larger than JPG and WebP. Measure both before deciding.
4. **Originals without loss where we make the picture ourselves.** JPG or WebP and then ASTC loses twice.
5. **ETC2:** the code names it, the engine has no encoder for it; an Android phone without ASTC gets plain RGBA8. Take the name out, or write the encoder if such phones matter.
6. **Relief of the statues.** 2,459 of about 2,630 model files of the kit carry a relief picture (normal map) beside their colour; the browser game's files keep it, the C++ game does not use it: `statues-webp` takes it out (as port/tools/ktx2webp.mjs did before), gltf.cpp does not read it, and statue_lit.h lights by the shape alone. To bring it back: keep it in the step (a parameter), read it in gltf.cpp, use it in statue_lit.h. ASTC 4x4, never 8x8 (port/MOBILE-TEXTURES.md); it is the largest of the three pictures (about 226 KB in KTX2). Try a few statues from near first, and see whether it is worth the size on a phone.

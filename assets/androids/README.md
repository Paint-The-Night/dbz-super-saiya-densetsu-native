# Android 18 and Android 17

These optional portraits do not replace any characters in the base game.
Each PNG is a 32×32 indexed image with 16 palette entries. Entry zero
is reserved for transparency. The black ink uses entry one.

- Each `.4bpp` contains sixteen SNES 8×8 tiles in row-major order.
- Each `.pal` contains sixteen little-endian BGR555 words.
- `androids.lz` is one game-format block, including the two-byte
  decompressed length. Point both portrait records at its start.
  Use face bit 0 for Android 18 and bit 1 for Android 17. Each needs
  its own palette pointer.

The block expands to 1,024 bytes. After tile interleaving, the first
512 bytes hold the upper tile rows of all four 16×16 quadrants of
Android 18 followed by those of Android 17. The last 512 bytes hold
the corresponding lower rows. Use a free region within one bank.
No ROM addresses or character IDs have been allocated.

To regenerate the block from this directory with the engine build,
write a new file and compare it with the distributed pair.

```sh
../../build-engine/dbz-portraits pack android-18.4bpp android-17.4bpp pair.lz
cmp pair.lz androids.lz
```

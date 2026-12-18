# aWarpSharpMT
Port of aWarpSharp plugin with new v2.6 API, x64 version and internal multi-threading.

Since 2.3.0 (ported from Selur's rewrite, the asm code is untouched):
- 32 bits float in all the functions
- `mask` of `aSobel()` and `aWarpSharp2()`: 0 is SEt's mask, 1 is MarcFD's edge mask
- `type` 2, 3, 4 of `aBlur()` and `aWarpSharp2()`: the three blurs of MarcFD's (bm=0 HQ, bm=1 fast 3-pass, bm=2 fast 1-pass)
- `wmode` of `aWarp()` and `aWarpSharp2()`: 1 is MarcFD's warp, depth stays in the aWarpSharp2 scale
- `original` of `aWarpSharp()` works with every planar format, it's the aWarpSharp2 path with the above, and it's true by default

See `aWarpSharp.txt` for the documentation.

## Build
Open `aWarpSharpMT.sln` with Visual Studio (MASM and C++ components) and build `Release` for `Win32` or `x64`.
The GitHub Actions workflow (`.github/workflows/build.yml`) does the same with MSBuild, and attaches the DLLs to the release of a `v*` tag.

# iPhone build: status and steps

Status 2026-12-15: the whole GDExtension compiles for iOS arm64 (0 errors), giving
`godot/bin/libcityport.ios.template_release.arm64.dylib` (10 MB). It has not run on a device yet.

## Build the library

Xcode is installed, but `xcode-select` points at the Command Line Tools, which have no iPhone SDK.
Pass `DEVELOPER_DIR` instead of switching the system setting.

Build in a separate copy. The iOS objects (`src/*.os`) have the same names as the macOS ones,
so building in place forces a full macOS rebuild afterwards.

```bash
B=/tmp/iosbuild; mkdir -p $B/godot
rsync -a --exclude '*.os' port/geo $B/
rsync -a --exclude '*.os' port/godot/src port/godot/SConstruct $B/godot/
(cd $B/godot && DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer scons -j4 platform=ios arch=arm64 target=template_release)
cp $B/godot/bin/libcityport.ios.template_release.arm64.dylib port/godot/bin/
```

godot-cpp for iOS is already built (`~/godot-tools/ios-cpp.log`, 2026-12-10).

## Still needed, in order

1. **Godot 4.5 export templates** (about 1 GB, from Godot's GitHub releases). Install them with
   Editor → Manage Export Templates. Not downloaded yet: this needs the owner's OK.
2. **Signing:** set `application/app_store_team_id` and a real `bundle_identifier` in
   `godot/export_presets.cfg` (both are placeholders now).
3. **Data packaging.** The game reads tiles and art from the repo's `public/` by absolute path:

   | Data | Size |
   |---|---|
   | paris-centre v3 tiles | 553 MB JSON |
   | san-francisco v3 tiles | 199 MB JSON |
   | facades, models, landmarks, roads, palms, flags | about 60 MB |

   An app bundle needs these under `res://` or downloaded into `user://`. This is the
   asset-manager decision: what ships in the app and what downloads per city.

   **Gzipped tiles already load.** When `x_z.json` is missing, the game reads `x_z.json.gz`
   (`geo/city_data.hpp` readTileText; zlib is linked in SConstruct and check.sh).
   Measured on a 319-tile sample, gzip -6 is 4.3x smaller, so paris-centre drops from about 553 MB
   to about 127 MB. A cite-mini ride from gzip-only tiles matched plain tiles on load time and
   tile waits. The repo still holds plain JSON; nothing in `public/` was changed.

   The iOS dylib in `godot/bin` was rebuilt with this change (2026-12-16) and links the system `/usr/lib/libz.1.dylib`.
4. **Export:** run `Godot --headless --path port/godot --export-release iOS`, then open the
   Xcode project, pick the device and run it. Measure with `GP_PROFILE=1` on the device.
   Use the `--quality=mobile` defaults (`src/quality.h`).

## Simulator attempt (2026-12-16)

- The xcframework `godot/bin/libcityport.ios.xcframework` holds a device slice (arm64) and a fat simulator slice
  (arm64 + x86_64). Build it with `xcodebuild -create-xcframework` from the copies built as described above
  (`ios_simulator=yes arch=arm64|x86_64`, combined with `lipo -create`).
- Export works: `Godot --headless --path godot --export-release iOS ../build/ios/cityport.xcodeproj`.
  It needed three project settings:
  - ETC2/ASTC import on;
  - `accessibility/general/accessibility_support=2`;
  - a 1024 icon, `godot/app_icon_1024.png`.
- **Blocker:** the official 4.8 templates' simulator engine (`libgodot.a`) is **x86_64 only**, and AccessKit has no
  x86_64 simulator slice. An AccessKit stub plus `-arch x86_64` builds and installs, but under Rosetta the app hangs
  before its first instruction: process state U, and even `simctl terminate` hangs.
- **Next step:** build Godot 4.8's iOS template from source with `ios_simulator=yes arch=arm64`.
  That is a long full-core compile.
- **Root cause, found later the same day:** an unsigned device build (`-sdk iphoneos`, `CODE_SIGNING_ALLOWED=NO`) fails
  to link on 5 iOS 26 SDK symbols: `CADynamicRange{Automatic,ConstrainedHigh,High,Standard}` and `MTLTensorDomain`.
  The Godot 4.8 templates were built with Xcode 26, but this Mac's Xcode has the iOS 18.5 SDK.
  **Update Xcode to 26 first.** After that, retry the device build, then the simulator: check whether the newer
  template's simulator slice is still x86_64-only.
- `SIMCTL_CHILD_GP_ARGS="--city=cite-mini --quality=mobile"` passes flags, because main.gd reads `GP_ARGS`.
  With no flags on iOS, the hands-off ride starts.

# ValanWM Testing

## Test environment

- Debian 13 (Trixie)
- X11 / Xephyr
- Valgrind Memcheck
- ValanWM 17.0 Alpha 1 development version
- Test date: 2026-11-29

## Running tests

Build ValanWM:

```bash
make -j$(nproc)
```

Start the test environment:

```bash
./tests/valgrind/run.sh
```

Run memory diagnostics:

```bash
./tests/valgrind/run.sh --valgrind
```

## Memory test results

| Memory category | With ValanNetwork | Without ValanNetwork |
|---|---:|---:|
| Definitely lost | 0 bytes | 0 bytes |
| Indirectly lost | 0 bytes | 0 bytes |
| Possibly lost | 1,296 bytes | 0 bytes |
| Still reachable | 740,301 bytes | 558,737 bytes |
| Reported errors | 3 | 0 |

The three possible memory leaks originate from thread-local storage allocations associated with GLib, GIO and libnm.

Disabling ValanNetwork eliminates all three reported errors. Further investigation of network resource cleanup may be appropriate.

No Valgrind suppressions were used.

## Known test environment limitations

- Dynamic Xephyr resizing may cause pointer coordinate and window geometry inconsistencies.
- Host keyboard shortcuts may interfere with the nested session.
- Audio resources are shared with the host system.
- Separate D-Bus sessions may encounter desktop portal conflicts.

Starting Xephyr at the desired resolution avoids the observed pointer coordinate problem.

## Testing philosophy

Keep the implementation simple, investigate errors rather than hide them, and document known limitations openly.

A successful test does not guarantee the absence of bugs.
## GLASS texture rendering

- Configurable texture alpha: 0–255.
- XRender 0.10 or later required for SolidFill.
- XRender capability detection cached during initialization.
- Opaque gradient fallback when XRender is unavailable.
- No external compositor required.

### Test results

- Resolution: 1024x600 (Xephyr).
- Alpha values tested: 0, 128, 180 and 255.
- Theme switching between Emerge and ValanHoneycomb successful.
- XRender 0.11 and disabled XRender tested successfully.
- X11 resources stabilized after repeated menu highlighting.

Stable X11 resource usage:

- Windows: 117
- GCs: 27
- Pixmaps: 16
- Pictures: 2
- Pixmap memory: 1,332,828 bytes
- Total estimated resources: 1,345,916 bytes

Valgrind results before the final version check:

- Definitely lost: 0 bytes
- Indirectly lost: 0 bytes
- Possibly lost: 1,296 bytes in 3 blocks
- Still reachable: 707,012 bytes
- Error summary: 3 errors from 3 contexts

### Testing without XRender

```sh
VALAN_TEST_XRENDER=0 VALAN_TEST_SIZE=1024x600 ./tests/valgrind/run.sh
```

Actual XRender versions older than 0.10 remain untested.
## GLASS menu title rendering

- Reuses the existing GLASS texture flag and alpha blending.
- Independently configurable title alpha.
- Private glass pixmap managed by FbPixmap.
- Shared image cache remains unmodified.
- Foreground text rendered separately.
- Opaque gradient fallback without XRender.

### Test results

- Xephyr resolution: 1024x600.
- 70 consecutive Reconfigure operations.
- Repeated theme switching between Emerge and ValanHoneycomb.
- No observed continuous X11 resource growth.
- Rendering tested with and without XRender.

Stable X11 resources after repeated theme switching:

- Windows: 117
- GCs: 27
- Pixmaps: 17
- Pictures: 3
- Pixmap memory: 1,311,684 bytes
- Total estimated resources: 1,324,796 bytes

### Valgrind

- Definitely lost: 0 bytes
- Indirectly lost: 0 bytes
- Possibly lost: 1,296 bytes in 3 blocks
- Still reachable: 706,980 bytes in 3,164 blocks
- Error summary: 3 errors from 3 contexts

### Known limitations

- Marble texture alignment between the title and menu frame is not continuous.
- Actual XRender versions older than 0.10 remain untested.
- The additional persistent XRender Picture observed after the initial theme switch has not been attributed to a specific component.
- Valgrind error counts match previous tests, but individual stack traces have not been compared.
## Interactive workspace triangles

- Direct workspace selection using Button1.
- Entire triangle clickable, including transparent interior.
- Separate InputOnly windows managed by FbWindow.
- Shared desktop LayerItem for visual and input windows.
- Button4 selects the previous workspace.
- Button5 selects the next workspace.
- No additional permanent pixmaps required by the input windows.

### X11 resource stress test

- Windows: 121
- GCs: 27
- Pixmaps: 23
- Pictures: 4
- Glyphsets: 11
- Pixmap memory before: 1,853,240 bytes
- Pixmap memory after: 1,823,488 bytes

No continuous resource growth observed during repeated workspace switching.

### Valgrind

- Definitely lost: 0 bytes
- Indirectly lost: 0 bytes
- Possibly lost: 1,296 bytes in 3 blocks
- Still reachable: 706,980 bytes in 3,164 blocks
- Error summary: 3 errors from 3 contexts

### Known limitations

- Mouse wheel direction is currently hardcoded.
- ShapeInput requires XShape 1.1.
- Individual Valgrind error stack traces have not been compared.
- Input window stacking beneath ordinary application windows remains to be verified.
## Rounded toolbar geometry and metallic antialiasing

Test date: 2026-12-01

- Verified roundleft, roundright, roundboth and default.
- Verified rectangular geometry with shaping disabled.
- Verified 4x4 supersampling and continuous normal-based lighting.
- Matched window geometry to metallic subpixel coverage.
- Verified theme switching between Emerge and ValanHoneycomb.
- No new library or compositor dependencies.

### X resource stability

After 150 reconfigurations:
- Windows: 121
- GCs: 27
- Pixmaps: 11
- Pictures: 0
- Total bytes: 1119276

After 11 theme-switch cycles:
- Windows: 121
- GCs: 27
- Pixmaps: 14
- Pictures: 1
- Total bytes: 1242724

No continued resource growth was observed.

### Valgrind

- Definitely lost: 0 bytes
- Indirectly lost: 0 bytes
- Possibly lost: 1296 bytes in 3 blocks
- Still reachable: 740716 bytes
- Error contexts: 3 known GLib/GIO TLS allocations

### Known limitations

- XShape provides binary outer window geometry.
- Rounded metallic rendering currently requires
  a horizontal toolbar with zero X11 border width.
- Antialiasing falls back to mask-based rendering
  on unsupported color formats.
- Additional rendering cost has not been benchmarked.
- Initial resource increases remain unidentified.
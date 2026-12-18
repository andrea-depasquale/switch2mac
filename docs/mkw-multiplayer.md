# Mario Kart World 1.8.0 on Mac

This guide covers the combined 1.8.0 profile, Metal, input and Mac interface changes. Measurements are from development builds. Individual patches may expose fewer options.

## Quick start

### Before you build

| You need | Details |
|---|---|
| Mac | Apple silicon, macOS 26.6 or later. We tested 1.8.0 on an M4 Pro with 24 GB of unified memory. |
| Tools | Xcode and its command line tools, the Metal Toolchain in Xcode → Settings → Components, [Python 3.12+](https://www.python.org/downloads/macos/) and the [.NET 10 SDK](https://dotnet.microsoft.com/download/dotnet/10.0) |
| Storage | Allow about 50 GB free during the build. The game image alone is about 22 GB. |
| Game | Your own extracted **1.8.0** folder containing matching `exefs/` and `romfs/` directories from that update. The build also recognizes a `base/` directory containing both. |

### Build and play

Run these commands in Terminal. Replace the example path with the folder containing both game directories.

```bash
git clone https://github.com/andrea-depasquale/switch2mac.git
cd switch2mac
./switch2mac.py setup
```

Check the output for missing tools before building. The first shader compilation can take 10–20 minutes and use all CPU cores.

```bash
./switch2mac.py build "/path/to/your/extracted-game" && ./switch2mac.py install
```

1. Open **Applications → Mario Kart World**. Installation replaces an earlier copy. The first macOS scan can take 1–3 minutes without a window or Dock icon. Launch once and wait for the pipeline preparation screen.
2. For local multiplayer, connect your controllers in macOS, then choose **Multiplayer** in the game. Press **2** to adjust settings.

The app is locally signed and has not been notarized. Game files and build outputs stay on your Mac. Keep the finished app and the entire `work/` folder private.

## Performance

![Four-player VS Race on an M4 Pro over 50 minutes. Mean frame rate was 30.6 fps. Memory footprint rose from 11.4 GiB to 13.1 GiB and levelled off near the end.](split-screen.svg)

Measurements for **1.8.0 at 2560 × 1440** on an M4 Pro with 24 GB, macOS 27 and performance mode enabled. These are separate runs with different courses.

| Players | Mean fps | Test |
|---|---:|---|
| 1 | 59.5 | Short single-player time trial |
| 2 | 59.8 | 6,000 frames on Moo Moo Meadows with both vegetation fixes |
| 3 | 30.4 | Four minutes, including the fourth spectator view |
| 4 | 30.6 | 50 minutes of VS racing with all four karts driving |

The chart shows 304 consecutive 300-frame samples, including course changes. The four-player process peaked at **13.42 GiB** according to macOS. System swap usage still rose by about 4.7 GiB. Three- and four-player benchmarks predate the vegetation fixes. Results vary by course, display and available memory. [Test details, limitations and individual off switches](#split-screen-performance-on-180)

## Controls and settings

| Action | Key or setting |
|---|---|
| Cycle compact, detailed and hidden performance overlay | **1** |
| Open settings / close settings | **2** / **Esc** |
| Toggle fullscreen | **Control + Command + F** or the green window button |
| Move / D-pad | **WASD** / **arrow keys** |
| A, B, X, Y / L, R / ZL, ZR | **J K U I** / **Q E** / **L R** |
| Plus, minus / stick presses | **Return, Tab** / **F, G** |
| Quit | **Command + Q** |

Controller buttons follow Nintendo positions. On an Xbox controller, **B confirms** and **A goes back**. Hold split Joy-Con halves sideways. Motion controls are unavailable while split.

**Play** and **Controls** show everyday choices first. Expand **Advanced settings**, **Advanced controls** or **Testing & diagnostics** for more. A change count shows which groups have overrides. Display mode, the overlay and Joy-Con splitting apply immediately. Restart for other changes.

To restore the recommended defaults, hold **Option** while opening the app, then choose **Reset** and **Play**. Performance mode skips one reflection update. Turn it off for full reflections.

## Split-screen performance on 1.8.0

The Mac app and `./switch2mac.py run` use the **(recommended)** settings below. Open the in-game settings with **2**. The app keeps saved preferences through updates. Hold Option at launch and choose **Reset** and **Play** to restore the current defaults. Raw runs skip saved preferences.

To check the effective raw settings or try one change for a single run, use these commands from the project root.

```bash
./switch2mac.py run --print
./switch2mac.py run DM_SPARSE_RT=0
```

In a 50-minute four-player VS test on an M4 Pro with 24 GB, the development build averaged 30.6 fps. The process peaked at 13.42 GiB and ended at 13.09 GiB. System swap usage increased by 4.7 GiB. The last three five-minute windows averaged about 13 GiB each. Course selection and memory pressure from other apps affect these results.

| Setting | Effect | To revert |
|---|---|---|
| `DM_FULLSCREEN=1` | Start in fullscreen on the selected display | `0` |
| `DM_NVN_NX2_SCENERY=1` | Reset the scenery count before building the list of nearby objects | `0` |
| `DM_NVN_NX2_RANGE_SIZE=1` | Keep scenery draw ranges separate from the shared counter | `0` |
| `DM_PRESENT_UPSCALE=metalfx` | Scale the image with MetalFX | `off` |
| `DM_FULLSCREEN_STYLE=auto` | Use borderless fullscreen on variable refresh rate screens and native fullscreen on fixed-rate screens | `native` or `borderless` |
| `DM_PRESENT_LATENCY_BY_SCREEN=1` | Reduce native fullscreen latency on fixed-rate displays | `0` |
| `DM_NVN_SKIP_FS=83ea368cd702b9de,b655102c70882fe9` | Skip one reflection update on both versions | `none` |
| `DM_NVN_TBDR=1` | Merge render passes. Keep `DM_NVN_TBDR_OFF=store` for correct kart rendering | `0` |
| `DM_NVN_ENC_THREAD=1` | Encode Metal commands on a separate thread | `0` |
| `DM_MEM_MAP_LIMIT=1` | Count alias mappings against the guest memory budget | `0` |
| `DM_NVN_PKG_WALL=1 DM_NVN_PKG_EVICT=4` | Reclaim idle packaged texture copies after four seconds of elapsed time | Set WALL to `0` and EVICT to `60` for frame-based aging, or EVICT to `0` to disable eviction |
| `DM_SPARSE_CHUNK_MB=8` | Grow sparse heaps in smaller increments | `0` |
| `DM_SPARSE_DRAIN=1` | Check for retired sparse textures on submission even if uploads have stopped | `0` |
| `DM_SPARSE_RT=1` | Keep eligible render targets sparse with separate writable tiles | `0` |
| `DM_NVN_SDX_CACHE=1 DM_NVN_CBUF_CACHE=1` | Cache shader binding slots and uniform buffer address translations | Set either to `0` independently |
| `DM_PAD_HOLD=1` | Keep disconnected players in the game with neutral input | `0` |
| `DM_PAD_COMPACT=1` | Assign replacement controllers to the lowest free slot after checking for a reconnect | `0` |
| `DM_RUMBLE_GAIN=3.0 DM_RUMBLE_FLOOR=0.25` | Amplify rumble and make quiet effects perceptible on supported controllers | Set gain to `1.0` and floor to `0`, or use `DM_RUMBLE=0` to silence rumble |

Joy-Con pairs stay together. Toggle **Split Joy-Con pair** in Controls to use the halves as two players immediately (`DM_JOYCON_SPLIT=1`). Each half has separate rumble and no motion input. Turn it off to rejoin the pair.

Set `DM_SETTINGS_GROUPS=0` to show all options without expanding groups. **Testing & diagnostics** offers memory logging, background input testing (`DM_FOCUS_IGNORE`) and scripted controller slots (`DM_TEST_PLAYERS`). The testing options and `DM_NVN_ASYNC_SUBMIT` default to off. For diagnostics, `DM_NVN_MEM_LIFE=1` logs pool lifetimes, delayed releases and texture memory. If the picture changes, try `DM_SPARSE_RT=0` first.

## Known issues

- **Lamp lights shine through walls at night** (local-light shadows are ignored). Not investigated yet.
- **Not a locked 60**: about 58 fps in races. The game's own frame-rate controller switches to 30 fps pacing whenever a frame takes longer than 16.7 ms, so heavy moments feel uneven.
- **Performance mode** skips the update of one environment-reflection chain (pixel shader `83ea368cd702b9de` in 1.0.0, `b655102c70882fe9` in 1.8.0; in split screen it runs once per player, ~4 ms a frame on the Mac for reasons not found yet). No visible difference was seen in play; turn it off in the settings for full reflections.
- **Split screen**. Fast render passes improved the two-player result from 40 to 59.8 fps in a 12-minute test. Three players averaged 30.4 fps with a fourth spectator view in a shorter test. Heavy four-player courses still take more than 16.7 ms per frame on the CPU and GPU.
- **Attachment stores**. Keep `DM_NVN_TBDR_OFF=store` in `env.txt`. The store optimization misses some bindless texture reads and leaves transparent karts with glowing outlines on the title screen.
- **Vegetation** passed a visual check with both fixes enabled on 1.8.0. In two-player testing on Moo Moo Meadows, drops of ten or more scenery instances in a frame fell from 56 to zero across both views over 6,000 frames. Three and four players still need a visual check with these fixes.
- **Shadows / detail in the distance** can flicker when driving fast (may be the game's own detail switching).
- **Memory** can still exceed 12 GiB. Older builds reached about 18 GB in extended free roam. The long test above covers four-player VS racing.
- **First start** shows a progress screen while the shared pipeline list (~12,000 entries) is built; a place the list lacks can still stutter once.
- **First start after each install** waits 1-3 minutes for macOS's scan of the app.
- Only the US English language list is offered (the dump has no control data).

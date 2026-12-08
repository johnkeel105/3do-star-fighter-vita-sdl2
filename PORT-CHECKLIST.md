# Port checklist — Star Fighter (SDL2 port) on Vita

Filled 2026-12-08 from evidence. Tick = verified with the evidence noted.
OWED = not yet demonstrated; do not treat as done.

## Reference
- [x] Original version/region/hash recorded — 3DO Star Fighter / Starfighter
  3000 (1995, Fednet/Krisalis). Port base: sassquad/3do-star-fighter,
  default branch `macos` (README SHA verified 2026-12-07). Local tree is an
  extracted tarball, not a git checkout. `SF_Resources` (423 MB) is the
  game's own data from the released source archive.
- [ ] Function map created and statused — N/A: this is a source port, not a
  decompilation; there is no function map.
- [x] Reference captures for title, menus, gameplay, bosses, endings, demos —
  desktop headless goldens exist in the port's test suite (186 passed);
  intro frames (StarLogo logo, Intro hangar/launch-grid/helmet scenes) and
  an in-mission frame verified visually on desktop 2026-12-07; Vita3K
  captures of the same Intro scenes at 852x480 in
  /tmp/sf2-75s.png, /tmp/sf2-150s.png, /tmp/sf3-420s.png, /tmp/sf3-470s.png.
- [ ] Original bugs to preserve listed; deliberate deviations scoped — N/A
  for the port; the one behavioural change is Vita defaults (WIDE=1,
  SCALE=2) and `ux0:data/starfighter/` paths, both Vita-build-only.

## Build
- [x] VitaSDK preset builds clean from a fresh checkout — VitaSDK 2026.08,
  gcc 15.2.0; SDL2 2.32.8 via `vdpm install sdl2`. `cmake -S vita -B
  build-vita && cmake --build build-vita` succeeds; Release/`-O3`.
  Warnings: exactly 1, `-Wformat-truncation` in `src/SF_NVRam.c`
  (`fullname` snprintf, pre-existing desktop code, not Vita-specific).
- [x] Engine/dependency pins recorded — SDL2 2.32.8 (`vita/sdl2 2.32.8-1`),
  VitaSDK 2026.08 series, `vita/CMakeLists.txt` (Release default,
  `-mcpu=cortex-a9 -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard`,
  clocks 444/222/222/166 via `scePowerSet*` in `plat_sdl.c`).
- [x] No ROMs or ripped assets in the repo — VPK contains only the binary,
  LiveArea art and README; `SF_Resources` is player-supplied, never packed.
- [x] Vita code gated on the toolchain marker (`DEFINED VITASDK`), optional
  PC backends off in the Vita configure — Vita code is `#ifdef __vita__`
  (`__vita__` predefined =1 by arm-vita-eabi-gcc, verified 2026-12-08);
  desktop build unaffected (`make HEADLESS=1` clean, `make test` 186 passed).
  Fixes needed for Vita that also touch shared code are guarded or are
  genuine upstream bugs (see `video_upscale` below).
- [x] SELF/VPK targets match the app `OUTPUT_NAME`; stale-SELF check (eboot
  hash changed) after present/audio edits — clean rebuild reproduced the
  identical SELF sha256 `73c73666…` pre-fix (deterministic); post-fix SELF
  is `2069b57202d4a526514412f68a052a8f866c23491dc03518de49eaa8539f75c6`
  (hash changed because `sf_videosys.c` changed — expected).

## Package
- [x] Title ID unique; VPK file name versioned — TITLE_ID `STFI00001`,
  TITLE `Star Fighter`, APP_VER `01.00` (verified by parsing param.sfo);
  VPK `StarFighter-vita-test1.vpk`, 1,177,781 bytes,
  sha256 `9d3797b306621528dd51b285a41ab5fd43fd850c9e5605d684d218d45cce240e`.
- [x] icon0/LiveArea PNGs are 8-bit indexed — `vita/audit-vpk.sh` PASSED:
  icon0 128x128, pic0 960x544, bg 840x500, startup 280x158, all mode P.
  Art generated from `SF_Resources/Images/Menu0.png`/`Menu1.png`
  (`vita/make_art.py`, PIL MEDIANCUT + Floyd-Steinberg, 256 colours).
- [x] VPK entry list matches runtime file opens — VPK has 8 files
  (param.sfo, eboot.bin, icon0/pic0/bg/startup/template.xml, README.txt);
  the game opens nothing from `app0:` at runtime; all game data is read
  from `ux0:data/starfighter/SF_Resources/` (proven by the Vita3K file-open
  trace: Data/Cosine, Palettes, Text, Video/StarLogo, Video/Intro, ...).
- [x] Player file paths documented (`ux0:data/<game>/...`) —
  `vita/README.txt` in the VPK: `SF_Resources` ->
  `ux0:data/starfighter/SF_Resources/`; saves/config/logs ->
  `ux0:data/starfighter/` (config.txt, boot.log, perf.log).
- [ ] GXM-mapped buffers page-aligned (kernel blocks, not `malloc`); CDRAM
  blocks rounded to 256 KiB — N/A: no direct GXM code; the game is a
  CPU framebuffer presented through SDL's named `VITA gxm` renderer
  (one texture upload per frame, GPU scaling). SDL owns the GXM buffers.
- [x] Audio opens at a supported rate with conversion at the backend
  boundary; open result logged — game wants 44100 Hz S16 stereo;
  `plat_audio_open` passes `SDL_AUDIO_ALLOW_FREQUENCY_CHANGE` on Vita and
  logs want-vs-have plus failures. IN VITa3K the open FAILS:
  `Couldn't open audio out port: 80260001` (SCE_AUDIO_OUT_ERROR_NOT_OPENED);
  Vita3K's own log shows `sceAudioOutOpenPort returned
  SCE_AUDIO_OUT_ERROR_NOT_OPENED` — the headless VM has no host audio
  device (ALSA "cannot find card '0'"), so Vita3K cannot create the port.
  Most likely a Vita3K/headless artifact, NOT a real-Vita bug; the game
  continues without audio (no crash). Real-hardware audio check OWED.

## Hardware
- [x] Vita3K: launch, title, menu, start, sound, exit — LAUNCH + TITLE:
  YES. Run 4 (900 s, shipped VPK): boots, GXM renderer `VITA gxm`,
  first frame 852x480, config.txt written; StarLogo (15 s) and Intro
  (373 s) and Krisalis (11 s) all render correctly, centred 4:3 with
  black side bars, scenes matching the desktop goldens; Fednet backdrop
  fades in; title menu reached 05:41:41 (Menu1.png open) and
  screenshotted: "Welcome To Star Fighter" / PLAY GAME / NEW GAME /
  SAVE GAME / LOAD GAME / CONFIGURE. Evidence:
  `~/workspace/starfighter-vita/vita3k-title-menu.png`,
  `vita3k-intro-frame.png`, `vita3k-fednet-fade.png`.
  Menu navigation, starting a mission, sound, exit: OWED — XSendEvent
  synthetic keypresses do not reach Vita3K's SDL frontend (two `x`
  presses during video playback did not skip), and the emulator
  presents at ~0.3 fps (perf.log: 3 windows of 120 presents, 363–374 s
  each, avg present ~2970–2990 ms) under software GL, so flight is not
  meaningfully testable in the emulator. Those checks belong on real
  hardware (Tyler's box).
- [ ] Real Vita: launch, speed, sound, pad/touch, saves, clean exit — all
  OWED (Tyler's box).
- [x] Crash path tested: boot log + dump captured on failure — boot.log is
  written crash-safely (open/write/close per line) to
  `ux0:data/starfighter/boot.log`; stages logged (resources, start,
  clocks, renderer, audio result, first frame). No crash occurred in
  emulator runs 2–3 after the `video_upscale` fix.
- [x] Boot log creates `ux0:data/<game>/` before first write; perf log
  records frame/audio/present time — `vita_ensure_data_dir()` makes
  `ux0:data/starfighter/` first (also the `savedir()` mkdir loop);
  perf.log: one line per 120 presents (fps + avg present ms).

## Release
- [ ] Test build published as prerelease with checks owed — NOT DONE:
  local only by task direction; publishing is the parent agent's call.
- [ ] Full release notes list fixes and known bugs — draft in the parent
  report (see below); not published.
- [ ] Lessons added back to the Vita Porting Guide — OWED (parent's call).

## Fixes and findings from this build (2026-12-08)
- `video_upscale` heap overflow (UPSTREAM BUG, fixed in `src/sf_videosys.c`):
  at SCALE=2 + WIDE the vertical-replication `memcpy` copied a full row
  from `d` (offset by `SF_SCR_X0 * sf_scale` from the row start), writing
  106 pixels past the end of the 852x480 `big` buffer every video frame.
  ASan on desktop: heap-buffer-overflow WRITE of 1704 bytes in
  `video_upscale` (`sf_videosys.c:136`) via `video_play` during StarLogo.
  The overflow corrupted the heap; the next `free()` at video teardown
  faulted (Vita3K run 1: `Invalid write at 0x8/0xc` in `_free_r`), the
  following videos failed, and the game stalled at the Fednet fade.
  Fix: replicate from the row start, not from `d`. Verified: ASan intro
  run 1500 frames, 0 errors, all three videos render; `make test`
  186 passed, 0 failed, 0 warnings, 4 skipped (no golden changes).
- Vita3K `invalid_access` storm during Intro indexing (~900k lines):
  sequential 16-bit stores from the inlined SDX2 audio decode
  (`video_play` -> `decode_sdx2`) into the growing `pcm` buffer are
  reported as writes to unmapped memory (addresses ~0x00f00000–
  0x01f70000). The identical code passes ASan/UBSan on desktop with no
  errors; OpenStallone under the same Vita3K setup logs ZERO
  invalid_access. Most likely a Vita3K heap-mapping limitation with the
  large allocations (100 MB video file + growing PCM buffer), not a game
  bug: the game keeps running and renders video correctly; the dropped
  writes only lose the video's audio in the emulator. Real-hardware
  audio check OWED.
- XSendEvent synthetic keypresses do NOT reach Vita3K's SDL frontend
  (two `x` presses sent to the Star Fighter window during video playback
  did not skip the video). Real input on hardware, or a longer emulator
  run, is the way to the title screen.
- Vita3K present rate under software GL is ~0.3 fps (avg present
  2977 ms) for this 852x480 texture-upload path; OpenStallone's title
  renders fine in the same setup, so the emulator display path works.

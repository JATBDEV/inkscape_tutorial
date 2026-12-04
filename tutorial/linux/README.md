# Tutorial Mode on Linux (build, test, click through)

Lets anyone (including Claude in a cloud container) build the fork, play every lesson and look at
screenshots without a Windows PC. Works on Intel (x86_64) and ARM (aarch64, e.g. Oracle Cloud Ampere).
Learners use Windows, so still do a final check there before a release.

## Quick start (Ubuntu 24.04)

```bash
tutorial/linux/install-deps.sh     # once, about 3 min
tutorial/linux/build.sh            # first time 40-60 min on 4 cores; with ccache a small change takes minutes
tutorial/linux/selftest.sh         # lint + plays every lesson on a virtual screen, about 2 min
```

`selftest.sh` writes to `build-linux/selftest/`:

- `report.txt`: PASS / FAIL / SKIP per step, same as the Windows "Test Tutorial Mode.bat".
- `shots/<lesson>-<nn>-<step>-a.png`: what the learner sees before doing the step; `-b.png`: after the panel moved on.
- `contact-sheet.png`: every `-a` shot on one page.
- `app.log`: the app's console output (look here if it crashes).

Screenshots come from setting `TMR_SHOTS=<folder>` with `TMR_SELFTEST`; see `src/tutorial/self-test.cpp`.

## Driving it by hand (click-through)

`session.sh` keeps the app running on a virtual screen (`:77`, 1600x1000) so you can poke it one
command at a time and look at the result:

```bash
S=tutorial/linux/session.sh
$S start                      # fresh profile, so the "Choose how it looks" start menu shows
$S shot /tmp/1.png            # look at it, read pixel positions off the image
$S click 1203 750             # "Continue with TMR Light"
$S click 1390 823             # "Start: Set up the document"
$S key ctrl+shift+d           # Document Properties
$S type "600"                 # typing goes to whatever has focus
$S windows                    # window titles and positions
$S stop
```

Set `TMR_PROFILE=<folder>` to keep a profile between runs. The app log is in `/tmp/tmr-session77/app.log`.

## What's in here

| File | What |
|---|---|
| `install-deps.sh` | apt packages for build, run and the virtual screen (Xvfb, Openbox, xdotool, ImageMagick) |
| `build.sh` | Linux twin of `tutorial/build.sh`. Same CMake options as Windows. Output `build-linux/install/bin/inkscape` |
| `headless.sh` | runs any command on a private virtual screen with Openbox (windows open maximised) and D-Bus |
| `selftest.sh` | lint + lesson playthrough + screenshots |
| `session.sh` | hand-driven click-through |
| `openbox-rc.xml` | window manager setup for the virtual screen |
| `Dockerfile` | the same, in a container (amd64 or arm64) |
| `../../.github/workflows/linux-selftest.yml` | GitHub Actions: builds on Intel and ARM and plays every lesson on every pull request; report and screenshots are attached to the run |

## Notes

- Without a window manager GTK windows open small and the "resume after a restart" check fails, so
  `headless.sh` and `session.sh` start Openbox.
- Fresh GitHub clones were missing `src/helper/sp-marshal.list` and `share/markers/markers.svg.h`
  (Inkscape's `.gitignore` hid them when the 1.4.4 source was imported) and had lost the executable
  bit on 62 upstream scripts. All restored from upstream `INKSCAPE_1_4_4`. Two not-vendored upstream
  folders are now optional in CMake: lib2geom's `src/toys` and the extension manager (`share/extensions/other/inkman`).
- PDF import stays off to match Windows, although Ubuntu's poppler would work.
- Next phase: host it on an Oracle Cloud Always Free ARM server and stream it to the browser
  (Xpra HTML5 or noVNC), so people can try it from a link.

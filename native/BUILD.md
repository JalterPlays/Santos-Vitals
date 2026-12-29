# Building Santos Vitals

Run from the repository root in Linux or WSL. The build uses Node.js 18+ with npm, Bash, a C++17 host compiler, MinGW-w64 for x86-64 with POSIX threads and windres, and nlohmann/json 3.11+. On Debian 13 use the following commands.

```sh
sudo apt-get install g++ g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 nodejs npm nlohmann-json3-dev
bash native/test.sh
bash native/build.sh
```

Set `JSON_INCLUDE` if the directory containing `nlohmann/json.hpp` is outside `/usr/include`. The first build runs `npm ci --ignore-scripts` in `native` to install the locked `@napi-rs/canvas` build dependency. This needs registry access or a populated npm cache. The executable at `native/build/SantosVitals.exe` needs only Windows system DLLs.

The skyline illustration and licensed fonts are in [art](art). [design.mjs](design.mjs) draws the dashboard textures, title, icons and gauge layers at double resolution. [assets.mjs](assets.mjs) generates the four chimes and version resources. [hud.hpp](hud.hpp) and [main.cpp](main.cpp) draw the Windows interface and animate the layers. After building, run `node web/bundle.mjs` to embed the same assets in the standalone HTML file. Make browser edits in [template.html](../web/template.html), [extras.css](../web/extras.css) and [app.js](../web/app.js).

## Publishing an update

The updater checks the latest stable release of [JalterPlays/Santos-Vitals](https://github.com/JalterPlays/Santos-Vitals/releases). It accepts an attached Windows EXE, or the packaged EXE and manifest in the release's exact source commit when no assets are attached. A tag or source push alone does not distribute an in-app update.

1. Bump the numbers in [version.h](version.h) to a higher numeric version and refresh the [Windows instructions](README.txt). The build derives the Windows file version, app manifest, update comparison and package metadata from that file.
2. Run `bash native/package.sh` from the repository root. It tests and builds the Windows app, bundles `web/index.html` and writes `windows/SantosVitals.exe` and `windows/manifest.json`. Review and test the EXE on Windows. Include the generated files in the same commit as their source and push the commit.
3. Create a release with the exact tag from the manifest, such as `v1.6.0`. Use the full 40-character commit ID as the target. Leave attachments empty for this method. Mark it as the latest stable release. Verify that the API returns the expected commit and tag.

For a clean checkout of the pushed commit, the following GitHub CLI commands publish this type of release. Review the changes, target and version first. Publishing distributes the code to both manual and automatic update checks.

```sh
repo=JalterPlays/Santos-Vitals
tag="v$(cat native/build/version.txt)"
commit=$(git rev-parse HEAD)
url="https://raw.githubusercontent.com/$repo/$commit/windows/SantosVitals.exe"
gh release create "$tag" --repo "$repo" --target "$commit" --title "Santos Vitals $tag" --notes "[Download SantosVitals.exe]($url)" --latest
gh api "repos/$repo/releases/latest" --jq '{tag_name,target_commitish}'
```

Alternatively, attach **SantosVitals.exe** directly to the GitHub release under that exact name. The updater then requires GitHub's SHA-256 digest and asset length. For safety, any nonempty attachment list disables the manifest method. A malformed or missing executable in that list causes the update to fail.

## Validation

The native tests cover elapsed-time adjustments, one-shot snoozes, simultaneous deadlines, disabled timers, session logging, profile and hotkey persistence, WAV playback data, and backward-compatible update handoffs. A deterministic sequence exercises 300,000 combinations of these timer actions. The tests run on the host without Windows.

The optional browser checks use Python 3 and Playwright. Install `playwright` in a virtual environment and run `python -m playwright install chromium`, or set `CHROMIUM` to the full path of an installed Chromium executable. Run `python web/test.py` from the repository root. It serves the bundled HTML in memory and checks timing, chimes, alerts, reduced motion, persistence and layout from 320 to 1920 pixels.

The release selection tests cover numeric version comparison, malformed metadata, unpinned targets, URL restrictions and missing hashes. Test the button from an earlier build in a separate writable folder. Confirm that a running session keeps its deadlines, a paused session stays paused and the old EXE is saved as a backup. Check again from the updated version to confirm it does not restart. Offline checks should leave the current session intact. The published build has no custom server or test URL option.

For a launch check, start the executable normally and verify one request for the latest release. A second instance and the restart after installation should skip this check. Disable the launch option, relaunch and check manually. During a pending install, verify that the user can finish a settings edit or HUD drag first.

Drag the floating HUD in both layouts. Verify Esc cancels, a completed drop survives a relaunch, and choosing a preset clears the custom position. Check that switching to another app lets clicks pass through. Host tests cover monitor offsets, scaling, stored coordinates and migration from v1.5.0.

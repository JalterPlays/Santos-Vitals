# Building Santos Vitals

Run from the repository root in Linux or WSL. The build uses Node.js 18+, Bash, a C++17 host compiler, MinGW-w64 for x86-64 with POSIX threads and windres, and nlohmann/json 3.11+. For example, on Debian 13 use the following commands.

```sh
sudo apt-get install g++ g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 nodejs nlohmann-json3-dev
bash native/test.sh
bash native/build.sh
```

Set `JSON_INCLUDE` if the directory containing `nlohmann/json.hpp` is outside `/usr/include`. The executable at `native/build/SantosVitals.exe` needs only Windows system DLLs. The build generates pixel art, icons and a chime locally. It requires no npm modules, signing key or GitHub credentials.

## Publishing an update

1. Bump the three numbers in [version.h](version.h). Use a strictly higher numeric version. The build derives the Windows version, manifest and updater version from this file.
2. Run both commands above, test the executable on Windows, then commit and push the source. Review the changes before publishing. A release author can distribute executable updates to anyone who clicks **Check for updates**.
3. Create a GitHub release in **JalterPlays/Santos-Vitals** for that commit. Use a tag such as `v1.2.1` matching the build. Upload **SantosVitals.exe** with that exact name. Publish as the latest stable release. A source commit or tag alone does not distribute an update.
4. Verify that the release asset digest matches the built file. Test the button from an earlier build in a separate writable folder, both paused and running.

With a clean checkout of the pushed commit and an authenticated GitHub CLI, the publishing step can be done with the following commands. Review the tag, target and asset before executing.

```sh
repo=JalterPlays/Santos-Vitals
tag="v$(cat native/build/version.txt)"
gh release create "$tag" native/build/SantosVitals.exe --repo "$repo" --target "$(git rev-parse HEAD)" --title "Santos Vitals $tag" --generate-notes --latest
sha256sum native/build/SantosVitals.exe
gh api "repos/$repo/releases/latest" --jq '.assets[] | select(.name=="SantosVitals.exe") | .digest'
```

The release selection tests cover version comparison, malformed metadata, unexpected URLs and missing hashes. For an end-to-end smoke test, confirm that an up-to-date client does not restart, an upgrade preserves deadlines and writes a backup, and a failed check leaves the current session intact. The published build has no custom update server or test URL option.

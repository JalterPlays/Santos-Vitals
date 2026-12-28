# Building Santos Vitals

Run from the repository root in Linux or WSL. The build uses Node.js 18+, Bash, a C++17 host compiler, MinGW-w64 for x86-64 with POSIX threads and windres, and nlohmann/json 3.11+. For example, on Debian 13 use the following commands.

```sh
sudo apt-get install g++ g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 nodejs nlohmann-json3-dev
bash native/test.sh
bash native/build.sh
```

Set `JSON_INCLUDE` if the directory containing `nlohmann/json.hpp` is outside `/usr/include`. The executable at `native/build/SantosVitals.exe` needs only Windows system DLLs. The build generates pixel art, icons and a chime locally. It requires no npm modules, signing key or GitHub credentials.

## Publishing an update

The updater checks the latest stable release of [JalterPlays/Santos-Vitals](https://github.com/JalterPlays/Santos-Vitals/releases). It accepts an attached Windows EXE, or the packaged EXE and manifest in the release's exact source commit when no assets are attached. A tag or source push alone does not distribute an in-app update.

1. Bump the numbers in [version.h](version.h) to a higher numeric version. The build derives the Windows file version, app manifest, update comparison and package metadata from that file.
2. Run `bash native/package.sh` from the repository root. It tests and builds the Windows app and writes `windows/SantosVitals.exe` and `windows/manifest.json`. Review and test the EXE on Windows. Include both files in the same commit as their source and push the commit.
3. Create a release with the exact tag from the manifest, such as `v1.2.0`. Use the full 40-character commit ID as the target. Leave attachments empty for this method. Mark it as the latest stable release. Verify that the API returns the expected commit and tag.

For a clean checkout of the pushed commit, the following GitHub CLI commands publish this type of release. Review the changes, target and version first. Publishing authorizes anyone clicking **Check for updates** to install the code.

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

The release selection tests cover numeric version comparison, malformed metadata, unpinned targets, URL restrictions and missing hashes. Test the button from an earlier build in a separate writable folder. Confirm that a running session keeps its deadlines, a paused session stays paused and the old EXE is saved as a backup. Check again from the updated version to confirm it does not restart. Offline checks should leave the current session intact. The published build has no custom server or test URL option.

# Santos Vitals

A Windows companion for GTA RP. Set independent hunger and thirst timers, then stay in character. Get a chime and a click-through reminder when it's time to eat or drink. The gauges show time left on your timers. Santos Vitals runs independently of GTA and FiveM.

**[Download SantosVitals.exe for Windows 10/11 x64](https://raw.githubusercontent.com/JalterPlays/Santos-Vitals/main/windows/SantosVitals.exe)** · [Watch the demo with sound](docs/santos-vitals.mp4) · [All releases](https://github.com/JalterPlays/Santos-Vitals/releases)

![Santos Vitals dashboard with independent hunger and thirst gauges, meal and drink controls, server profiles and session stats](docs/santos-vitals.png)

## Getting started

1. Save the EXE in a writable local folder, such as a folder under Documents. Double-click it. No installer or administrator access is required.
2. **Hunger** and **Thirst** each start at **120 minutes**. Set your preferred intervals, then click **Set default** beneath each timer to keep them for this server. You can switch either reminder off.
3. Use **Test reminder** to try your chimes and pop-up. Select **Start session** and minimize the app. If the game covers the alerts or mini HUD, use borderless windowed mode.

## Timer controls

| Control | What it does |
| --- | --- |
| **−**, **+**, arrow keys, **+5 min**, **+10 min** | Adjust the interval and remaining time by the same amount, including while paused. With 30 minutes left on a 120-minute timer, **+** now leaves 31 minutes and changes the interval to 121. |
| Type a number | Enter 1 to 999 minutes to start a fresh countdown on just that timer. Enter applies your edit and Esc cancels it. |
| **I ate** or **I drank** | Record the action in your session stats and restart only the corresponding timer. |
| **Snooze** | Delay one reminder by 5 or 10 minutes. Within a minute of an alert, the delay starts immediately. Otherwise it extends the time left. Your interval and default stay the same. |
| **Pause session** | Freeze both countdowns and the time-in-city clock. You can still log meals and drinks. |
| **Reset** | End the session, clear its stats and reload both saved defaults. Reopening the app also loads your defaults. |

Gauges turn red over the last quarter of the countdown. A low warning pulses over the final 10%. When both timers reach zero together you get one combined reminder. The countdowns repeat automatically.

## Settings

- **Profiles** stores up to eight named servers. Each has separate default intervals and reminder switches. Select a server on the dashboard to switch. You'll be asked before ending an active session.
- **Sound & alerts** has four chimes, independent hunger and thirst selections, volume and sound previews. You can also choose a local 16-bit PCM WAV up to 5 seconds and 1 MB, mono or stereo at 8–48 kHz. Keep it in place. If it goes missing, the app uses a built-in sound. Adjust the pop-up corner, size, opacity and duration from 3 to 30 seconds.
- **HUD & tray** lets you choose bars or rings, position, size and opacity for the floating mini HUD. You can also control launch updates and motion. Animations respect the Windows animation setting.
- **System tray** keeps reminders running when minimized. Click the icon to restore the app or right-click for session controls. Closing exits by default. With **Close to tray** enabled, right-click the icon and select **Exit Santos Vitals** to quit.

### Move the mini HUD

[Watch the 16-second walkthrough](docs/move-hud.mp4)

Turn on **Mini HUD** and keep Santos Vitals in front. Six dots appear beside the HUD status. Drag anywhere on the HUD to move it, even to another monitor. Release to save the position or press Esc during the drag to cancel. Switch back to your game or minimize Santos Vitals and clicks pass through again. Reminders always let clicks through.

Choose **Settings → HUD & tray → Position** to snap back to a corner. If you disconnect a display, the HUD stays accessible on your primary screen.

![Mini HUD with two live countdowns](docs/mini-hud.png)

### Global hotkeys

Turn them on in **Settings → Hotkeys**. Click any binding and press your preferred combination to reassign it. An unavailable binding is marked in red. Press Esc to cancel an edit.

| Default | Action |
| --- | --- |
| Ctrl + Alt + F | I ate |
| Ctrl + Alt + D | I drank |
| Ctrl + Alt + B | I ate and drank |
| Ctrl + Alt + 5 | Snooze 5 minutes |
| Ctrl + Alt + 0 | Snooze 10 minutes |
| Ctrl + Alt + P | Start, pause or resume |
| Ctrl + Alt + H | Toggle the mini HUD |

The snooze shortcuts and tray menu target alerts from the last minute first, then the nearest timer. Tied timers snooze together.

Preferences are stored in `%LOCALAPPDATA%\SantosVitals\settings.ini` and `profiles.json`. Chimes, hotkeys, pop-ups and HUD preferences apply to every server. Earlier saved defaults carry over to the first profile. The app works offline and does not connect to your game or read character stats.

## Updating

**Upgrading from v1.5.0?** Click **Check for updates** once. Starting with v1.6.0, Santos Vitals checks GitHub in the background each time you launch the Windows app. You can disable **Settings → HUD & tray → Check for updates on launch** and use the manual button at any time.

- When a newer stable release is available, the app verifies it, replaces the EXE and reopens automatically. Finish any settings edits and return to the dashboard to let it restart. Running timers keep their deadlines and paused timers stay paused. The automatic restart skips the launch check.
- The app requests this repository's latest published stable release over HTTPS. It sends no settings or game information. You can still use reminders offline.
- Updates must match the expected release URL, filename, size, SHA-256 digest from the release or its pinned manifest, Windows app identity and version. The app rejects older versions, prereleases and malformed downloads. This trusts GitHub and the repository's release publishers. The EXE is unsigned and Windows may show an unknown-publisher warning.
- A versioned `.bak` file keeps the previous EXE. If the replacement fails to start, the app attempts to restore it. After a successful update you can delete the old backup. For manual recovery, close the app and rename the backup to an unused `.exe` filename.
- If the check fails, try again later or use the [release page](https://github.com/JalterPlays/Santos-Vitals/releases/latest). For installation errors, move the EXE to a writable local folder and retry.

## Source

See [build, test and publishing instructions](native/BUILD.md) for the native Windows app. The [standalone HTML edition](https://raw.githubusercontent.com/JalterPlays/Santos-Vitals/main/web/index.html) includes the timer controls, profiles, chimes and session stats. Save the HTML and keep it open while playing. Its shortcuts work in the focused tab and you can drag its mini HUD within the page. Desktop notifications require browser permission. Browser power saving may delay reminders in background tabs. The system tray and in-place updater are Windows features.

The artwork uses [Barlow and Barlow Condensed](native/art/fonts/barlow-LICENSE.txt) and [Anton](native/art/fonts/anton-LICENSE.txt) under the SIL Open Font License. The updater uses [nlohmann/json](native/THIRD-PARTY.txt).

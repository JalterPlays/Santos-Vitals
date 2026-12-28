# Santos Vitals

Food and drink reminders for GTA RP. Pick two intervals, start your session and minimize the app. You'll hear a chime and see a brief pop-up when it's time to eat or drink. The pop-up lets clicks through and leaves keyboard focus in the game.

**[Download SantosVitals.exe for Windows 10/11 x64](https://raw.githubusercontent.com/JalterPlays/Santos-Vitals/main/windows/SantosVitals.exe)** · [Watch the demo with sound](docs/santos-vitals.mp4) · [All releases](https://github.com/JalterPlays/Santos-Vitals/releases)

![Santos Vitals at sunset with orange Hunger and blue Thirst countdown gauges](docs/santos-vitals.png)

## Getting started

1. Save the EXE in a folder you can write to, such as a folder under Documents. Double-click it. No installer or admin access is required.
2. **Hunger** and **Thirst** both start at **120 minutes**. Type a value from 1 to 999 or use the − and + buttons to adjust by one minute. Turn either timer off if you only need one.
3. Press **+5 min** or **+10 min** on either timer to increase its interval. During a running or paused session the same amount is added to the remaining time, preserving elapsed progress. A shortcut dims if it would exceed 999 minutes.
4. To keep an interval, click **Set default** under that timer. The filled star shows its saved value. **Reset** stops the session and restores both saved defaults. Reopening also restores them. Each timer can have a different default.
5. Use **Test reminder** to try the chime and pop-up. If an exclusive full-screen game hides the pop-up, try borderless windowed mode.
6. Select **Start session**. You can minimize the app or pause the countdowns. Closing the app ends the session.

When upgrading from an older version, the original 30-minute food and 15-minute drink presets change to 120 minutes. Other previously saved intervals carry over. An update during an active or paused session preserves its timing until you reset or reopen.

Each gauge shows the percentage of the interval left until your next reminder. If both timers are due together, you get one combined alert. Preferences are saved in `%LOCALAPPDATA%\SantosVitals\settings.ini`. The app works offline and does not connect to your game or read character stats.

Switch **Motion** off for a still dashboard and pop-ups. The app also respects the Windows animation setting. Minimizing stops the dashboard animations while the timers keep running.

## Updating

Click **Check for updates** at the bottom right. If there's a newer stable release, the app verifies it, replaces the EXE and reopens automatically. Running timers keep their deadlines. Paused timers stay paused. If you're using an earlier build without this button, download the current EXE above once.

- Only a button click starts an update check. The Windows app requests this repository's latest published stable release over HTTPS. It sends no settings or game information.
- Updates must match the expected release URL, filename, size, SHA-256 digest from the release or its pinned manifest, Windows app identity and version. The app rejects older versions, prereleases and malformed downloads. This trusts GitHub and the repository's release publishers. The EXE is unsigned and Windows may show an unknown-publisher warning.
- A versioned `.bak` file keeps the previous EXE. If the replacement fails to start, the app attempts to restore it. After a successful update you can delete the old backup. For manual recovery, close the app and rename the backup to an unused `.exe` filename.
- If the check fails, try again later or use the [release page](https://github.com/JalterPlays/Santos-Vitals/releases/latest). For installation errors, move the EXE to a writable local folder and retry.

## Source

See [build, test and publishing instructions](native/BUILD.md) for the native Windows app. An optional [standalone browser version](web/index.html) is also included. Download the HTML and keep it open while playing. Browser power saving can delay reminders in background tabs. In-place updates are a Windows app feature.

The artwork uses [Barlow and Barlow Condensed](native/art/fonts/barlow-LICENSE.txt) and [Anton](native/art/fonts/anton-LICENSE.txt) under the SIL Open Font License. The updater uses [nlohmann/json](native/THIRD-PARTY.txt).

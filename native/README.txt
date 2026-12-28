Santos Vitals for Windows 10/11 (x64)
=====================================

Double-click SantosVitals.exe. There is no installer or browser to set up.

1. Hunger and Thirst each start at 120 minutes. Click a number and type
   1 to 999, use the arrow keys, or use + and -. Enter applies the edit.
   Escape cancels it. These edits restart only the selected countdown.
   The +5 min and +10 min shortcuts extend the interval AND the time
   remaining, even when paused. They dim if the result would exceed 999.
   Click Set default beneath either interval to keep it. A filled star
   shows its saved value. Reopening the app loads both saved defaults.
2. Use Test reminder to check the sound and pop-up. Switch either one off
   if desired. At least one alert method stays enabled.
3. Click Start session and minimize the window. Closing it ends the session.
   Open the same executable again to bring a minimized window back.
4. Each timer repeats independently. If both are due, you get a single
   combined alert. Pause freezes the remaining time. Reset stops the
   session and restores each timer's saved default.
5. Use Motion to turn off dashboard and pop-up animations. The switch
   follows Windows when system animations are disabled. Minimizing the
   app stops dashboard animation and keeps your timers running.

The gauges show how much time is left until the next reminder. Santos
Vitals works independently of the game and cannot read character stats.

The pop-up stays for eight seconds near the lower right of the active
monitor. It lets mouse clicks through and doesn't take keyboard focus.
Exclusive full-screen games can cover the pop-up. Try borderless windowed
mode if that happens. The chime uses your Windows playback device.

On first launch Santos Vitals imports existing Camp Timer preferences.
Settings are stored in %LOCALAPPDATA%\SantosVitals\settings.ini. To remove
the app, close it and delete the EXE. Delete that settings folder too if
you want to forget your preferences. Santos Vitals does not run on startup.

Barlow, Barlow Condensed and Anton use the SIL Open Font License 1.1.
Their notices are in executable resources 112 and 118 and in the files
barlow-LICENSE.txt and anton-LICENSE.txt.

Updates
-------

Click Check for updates to install a newer stable Windows version from
https://github.com/JalterPlays/Santos-Vitals/releases. The app checks
only when clicked. It verifies the file, updates the EXE in place and
reopens with the current countdowns. Keep the EXE in a writable folder.

On upgrade, the old 30-minute food and 15-minute drink presets become
120 minutes. Other saved lengths become your new defaults. Active and
paused sessions retain their current timing until reset or closed.

A backup named like SantosVitals.exe.v1.2.0.12345678.bak stays beside
the app. You can remove old backups after confirming the update works.
To restore a backup, close Santos Vitals and rename the backup to an
unused .exe filename. Settings are separate from the executable.

The updater trusts GitHub and the repository's release publishers.
The build is unsigned. It does not require an administrator account.
The nlohmann/json license is in resource 114 and THIRD-PARTY.txt.

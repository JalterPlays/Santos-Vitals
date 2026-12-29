Santos Vitals v1.6.0 for Windows 10/11 (x64)
============================================

Save SantosVitals.exe in a writable folder and double-click it.
No installer or administrator access is needed.

During a session
----------------
1. Hunger and Thirst start at 120 minutes each. Type 1 to 999 minutes
   and press Enter to start a new countdown on that timer. Esc cancels.
2. Use - or +, the arrow keys, +5 min or +10 min to adjust an interval.
   These controls preserve elapsed time, including while paused. If
   30 minutes remain, + adds one minute and leaves 31 minutes.
3. Set default saves the selected interval for this server. Reset ends
   the session and restores both defaults. Reopening also loads them.
4. Start session begins both enabled timers. Test reminder lets you hear
   the chime and see the alert without changing the countdowns.
5. Click I ate or I drank to count a meal or drink and restart its timer.
   Pausing stops the time-in-city clock as well as both countdowns.
6. Snooze delays just one reminder by 5 or 10 minutes. Within a minute
   of a reminder, the delay starts now. Otherwise it extends time left.
   It never changes the repeating interval or saved default.

Settings
--------
Profiles stores up to eight server names, timer defaults and switches.
Switching servers ends the current session. The app asks first.

Sound & alerts lets you choose two chimes, volume, pop-up duration,
corner, size and opacity. For a custom chime, choose a local WAV file
up to 5 seconds and 1 MB, 16-bit PCM, mono or stereo, 8 to 48 kHz.
Keep the file in place. A missing file falls back to a built-in sound.

Mini HUD shows bars or rings over your game. With Santos Vitals in
front, drag anywhere on the floating HUD, including to another monitor.
Release to save or press Esc while dragging to cancel. To return to a
corner, open Settings > HUD & tray > Position and choose one.
Clicks pass through the HUD when you switch back to the game or
minimize the app. Alerts always let clicks through. Use borderless
windowed mode if a full-screen game covers them.

Minimize sends the app to the tray by default. Click its icon to open
it or right-click for controls. Close normally exits. If you enable
Close to tray, use Exit Santos Vitals in the tray menu to quit.

Global hotkeys start off. Enable and customize them under Hotkeys.
Hold Ctrl and Alt together and press one of these default keys.

  F    I ate                  D    I drank
  B    I ate and drank        P    Start, pause or resume
  5    Snooze 5 minutes       0    Snooze 10 minutes
  H    Show or hide the mini HUD

Snooze shortcuts target recent alerts first, then the next timer.
Tied timers snooze together. Unavailable keys can be reassigned.

Updates and storage
-------------------
On launch the app checks for a new stable Windows build at
https://github.com/JalterPlays/Santos-Vitals/releases in the background.
New releases are verified and installed automatically. Finish any edits
and return to the dashboard to allow the restart. The app reopens with
your running or paused timers intact. Reminders still work offline.

To use manual updates only, turn off Check for updates on launch in
Settings > HUD & tray. The dashboard update button is always available
between checks.

A versioned .bak file beside the EXE preserves your previous version.
For manual recovery, close the app and rename that backup to an unused
.exe filename. You can remove backups after verifying the update.

Settings are in %LOCALAPPDATA%\SantosVitals under settings.ini and
profiles.json. The app uses your timer settings and manual logs.
It does not read the game or send your settings to GitHub.

The EXE is unsigned. The updater trusts GitHub and this repository's
release publishers. See THIRD-PARTY.txt and the included font licenses.

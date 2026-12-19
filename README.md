# Stick Angle Mapper + Mouse Free Look

Native Windows C utility that drives **one virtual Xbox 360 controller** from the keyboard and mouse. It combines a fixed-angle stick mapper with Rocket League style mouse free look.

## Features

All features write into the same `XUSB_REPORT` of a single ViGEm target, so the game sees one controller:

- **Left stick**: two bindable fixed-angle actions (Macro 1 and Macro 2).
- **Right stick**: relative mouse movement while **Left Alt** is held.
- **A button**: bindable keyboard key or mouse button.

## Requirements

- Windows 10/11 x64
- [ViGEmBus](https://github.com/nefarius/ViGEmBus) driver installed
- x64 `ViGEmClient.dll` (the Python `vgamepad` package includes one)
- MinGW-w64 GCC, to build from source

## Build and run

1. Put the x64 `ViGEmClient.dll` in `third_party\`. It is not tracked by git.
2. Double-click `build_mingw.bat`.
3. Run `build\StickAngleMapper.exe`.

## Project layout

| Path | Contents | In git |
| --- | --- | --- |
| `src\` | C source, see [Source layout](#source-layout) | yes |
| `build_mingw.bat` | Build script | yes |
| `third_party\` | `ViGEmClient.dll` | no |
| `build\` | EXE, copied DLL and your settings | no |
| `archive\` | Earlier versions, if you have them | no |

## Source layout

`core\` is the input and controller logic and knows nothing about the windows. `ui\` builds on top of it. Each header describes its module.

| File | Responsibility |
| --- | --- |
| `main.c` | Startup, message loop, shutdown |
| `common.h` | Includes and definitions shared by all modules |
| `core\config` | Settings and the INI file |
| `core\mapper` | Output thread: input events to controller report |
| `core\key_state` | Which keys and mouse buttons are held |
| `core\mouse_look` | Right stick and Left Alt state |
| `core\raw_input` | Win32 Raw Input registration and decoding |
| `core\virtual_pad` | ViGEm controller |
| `core\util` | Stateless helpers |
| `ui\main_window` | Layout, painting, message handling |
| `ui\controls\` | Custom button, slider, angle dial and stick preview |
| `ui\settings_view` | Keeps widgets and settings in step |
| `ui\numeric_edit` | Angle and sensitivity number boxes |
| `ui\binding_capture` | "Press a key..." mode |
| `ui\tray` | System tray icon and menu |
| `ui\draw`, `ui\antialias` | GDI and GDI+ drawing |
| `ui\fonts`, `ui\icons`, `ui\keys` | Fonts, generated icons, key names |
| `ui\theme.h`, `ui\control_ids.h` | Colours, layout, identifiers |

The output thread receives Raw Input itself, so a key press or mouse movement reaches the virtual controller without waiting for a timer or the windows. It also polls the bound keys about every 2 ms, in case an event is missed.

Settings changes made from the UI go through `ui\settings_view`, which updates the config, refreshes the widgets and saves half a second after the last change. A new `.c` file must be added to the list in `build_mingw.bat`.

## Usage

- **Start / Stop** runs the controller. **Reset** restores defaults.
- **Tray**, or the window's close button, hides the app to the system tray while it keeps running.
- In the tray, left-click the icon to restore. Right-click it to start or stop the controller, or to exit.
- Click a key button, then press a key or mouse button. **Esc** cancels, **Backspace** clears.
- Set an angle by dragging the dial, typing a value, or pressing **Up / Down** in the box.
- **Up / Down** steps 1 degree for angles and 0.05 for sensitivity.

### Fixed-angle actions

Defaults are `Mouse 4` (XButton1) for `245°` and `Mouse 5` (XButton2) for `295°`. `0°` is right, `90°` up, `180°` left and `270°` down. Output is full stick. If both actions are held, the most recently pressed one wins.

### Mouse free look

- Hold **Left Alt** to move the right stick with the mouse. This works while the game has focus (Win32 Raw Input).
- The stick stays where the mouse leaves it, clamped to the unit circle, and centers when Alt is released.
- Horizontal and vertical sensitivity range from `0.010` to `4.000`. Vertical inversion is supported.
- The A button defaults to `P` and does not require Alt.
- Left Alt is reserved and cannot be assigned to a binding.

### Input passthrough

Keyboard and mouse input is not suppressed: bound keys still reach the game. Remove conflicting in-game mouse camera bindings if they fight the virtual right stick.

## Configuration

Settings are saved in `stick_angle_mapper.ini` beside the EXE. Deleting `build\` also deletes your settings.

## Quick test

1. Open `joy.cpl` and press **Start**.
2. Hold each macro key: the left stick moves to its angle.
3. Hold Left Alt and move the mouse: the right stick moves, then centers on release.
4. Press the A binding: the A button lights up.
5. Hide to the tray and check that **Start / Stop** works from the tray menu.

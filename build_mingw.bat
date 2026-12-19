@echo off
setlocal
cd /d "%~dp0"

if not exist build mkdir build

rem Add new .c files to this list.
set SOURCES=src\main.c ^
 src\core\config.c ^
 src\core\key_state.c ^
 src\core\mapper.c ^
 src\core\mouse_look.c ^
 src\core\raw_input.c ^
 src\core\util.c ^
 src\core\virtual_pad.c ^
 src\ui\antialias.c ^
 src\ui\binding_capture.c ^
 src\ui\draw.c ^
 src\ui\fonts.c ^
 src\ui\icons.c ^
 src\ui\keys.c ^
 src\ui\main_window.c ^
 src\ui\numeric_edit.c ^
 src\ui\settings_view.c ^
 src\ui\tray.c ^
 src\ui\controls\button.c ^
 src\ui\controls\controls.c ^
 src\ui\controls\slider.c ^
 src\ui\controls\stick_views.c

echo Building Stick Angle Mapper + Mouse Free Look...
gcc -O2 -std=c11 -Wall -Wextra -mwindows -Isrc %SOURCES% -o build\StickAngleMapper.exe -luser32 -lgdi32 -lwinmm -lcomctl32 -lshell32 -lm
if errorlevel 1 (
    echo.
    echo Build failed. If StickAngleMapper.exe is running, exit it from the tray first.
    pause
    exit /b 1
)

if exist third_party\ViGEmClient.dll (
    copy /y third_party\ViGEmClient.dll build\ >nul
) else (
    echo Warning: third_party\ViGEmClient.dll not found. Put the x64 DLL beside the EXE.
)

echo.
echo Build complete: build\StickAngleMapper.exe
pause

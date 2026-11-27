@echo off
setlocal
set ROOT=%~dp0
set IMG=%ROOT%build\os.img
set QEMU_DIR=C:\Users\adaty\AppData\Local\Cosmos\Tools\qemu
set QEMU=%QEMU_DIR%\bin\qemu-system-x86_64.exe

if not exist "%IMG%" (
    echo Disk image not found. Run build.bat first.
    exit /b 1
)

echo Booting OS in QEMU...
echo VGA stays on the SDL window; COM1 boot log and syscalls come here.
echo.
"%QEMU%" -L "%QEMU_DIR%\share\qemu" -drive file="%IMG%",format=raw,if=ide -m 64 -no-reboot -serial stdio -display sdl
exit /b %ERRORLEVEL%

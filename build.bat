@echo off
setlocal EnableDelayedExpansion
set ROOT=%~dp0
set TOOLS=C:\Users\adaty\AppData\Local\Cosmos\Tools\llvm-tools\bin
set CLANG=%TOOLS%\clang.exe
set LLD=%TOOLS%\ld.lld.exe
set BUILD=%ROOT%build
set KSRC=%ROOT%src\kernel
set ASRC=%ROOT%src\apps
set BOOT0=%ROOT%src\boot\boot0\boot0.S
set STAGE2=%ROOT%src\boot\stage2\stage2.S
set KENTRY=%ROOT%src\boot\entry\kernel_entry.S

if not exist "%BUILD%" mkdir "%BUILD%"
if exist "%BUILD%\*.o" del "%BUILD%\*.o"
del "%BUILD%\boot0.bin" "%BUILD%\stage2.bin" "%BUILD%\KERNEL.ELF" 2>nul

echo [1/7] Assembling BIOS stage 1 and stage 2...
"%CLANG%" -target i386-unknown-none -c "%BOOT0%" -o "%BUILD%\boot0.o" || goto fail
"%LLD%" -m elf_i386 --image-base=0 --oformat=binary -Ttext=0x7C00 "%BUILD%\boot0.o" -o "%BUILD%\boot0.bin" || goto fail
"%CLANG%" -target i386-unknown-none -c "%STAGE2%" -o "%BUILD%\stage2.o" || goto fail
"%LLD%" -m elf_i386 --image-base=0 --oformat=binary -Ttext=0x7E00 "%BUILD%\stage2.o" -o "%BUILD%\stage2.bin" || goto fail

echo [2/7] Generating embedded SSFN2 font...
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%tools\mkssfn.ps1" -Output "%BUILD%\ssfn_font.h" || goto fail
set INCS=-I"%BUILD%" -I"%ROOT%src\Font" -I"%KSRC%"
for /d /r "%KSRC%" %%D in (*) do set INCS=!INCS! -I"%%D"
set AINCS=-I"%ASRC%"
for /d /r "%ASRC%" %%D in (*) do set AINCS=!AINCS! -I"%%D"

echo [3/7] Compiling kernel modules...
"%CLANG%" -target x86_64-unknown-none -c "%KENTRY%" -o "%BUILD%\kernel_entry.o" || goto fail
set KOBJS="%BUILD%\kernel_entry.o"
for /r "%KSRC%" %%F in (*.c *.S) do (
    set OBJ="%BUILD%\%%~nF.o"
    "%CLANG%" -target x86_64-unknown-none -std=c11 -ffreestanding -fno-stack-protector -fno-pic -fno-pie -mno-sse -mno-mmx -mno-red-zone -mcmodel=small -Wall -Wextra %INCS% -c "%%F" -o !OBJ! || goto fail
    set KOBJS=!KOBJS! !OBJ!
)

echo [4/7] Linking KERNEL.ELF...
"%LLD%" -m elf_x86_64 -T "%ROOT%linker.ld" %KOBJS% -o "%BUILD%\KERNEL.ELF" || goto fail

echo [5/7] Building userspace ELFs and kernel-space BINs...
if not exist "%BUILD%\fs\BIN\DRIVERS" mkdir "%BUILD%\fs\BIN\DRIVERS"
if not exist "%BUILD%\fs\USER" mkdir "%BUILD%\fs\USER"
copy /Y "%BUILD%\KERNEL.ELF" "%BUILD%\fs\KERNEL.ELF" >nul || goto fail

set CFLAGS=-target x86_64-unknown-none -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -mno-sse -mno-mmx -mno-red-zone -mcmodel=small -O2 -Wno-invalid-noreturn %AINCS%

"%CLANG%" %CFLAGS% -c "%ASRC%\console\console.c" -o "%BUILD%\app_console.o" || goto fail
"%LLD%" -m elf_x86_64 -T "%ROOT%tools\app.ld" "%BUILD%\app_console.o" -o "%BUILD%\fs\BIN\CONSOLE.ELF" || goto fail

for %%N in (hello kbd video) do (
    "%CLANG%" %CFLAGS% -c "%ASRC%\%%N\%%N.c" -o "%BUILD%\app_%%N.o" || goto fail
)
"%LLD%" -m elf_x86_64 -T "%ROOT%tools\child.ld" "%BUILD%\app_hello.o" -o "%BUILD%\fs\BIN\HELLO.ELF" || goto fail
"%LLD%" -m elf_x86_64 -T "%ROOT%tools\child.ld" "%BUILD%\app_kbd.o"   -o "%BUILD%\fs\BIN\DRIVERS\KBD.ELF" || goto fail
"%LLD%" -m elf_x86_64 -T "%ROOT%tools\child.ld" "%BUILD%\app_video.o" -o "%BUILD%\fs\BIN\DRIVERS\VIDEO.ELF" || goto fail

for %%N in (run timer net) do (
    "%CLANG%" %CFLAGS% -c "%ASRC%\%%N\%%N.c" -o "%BUILD%\app_%%N.o" || goto fail
    "%LLD%" -m elf_x86_64 -T "%ROOT%tools\module.ld" "%BUILD%\app_%%N.o" -o "%BUILD%\app_%%N.bin" || goto fail
)
copy /Y "%BUILD%\app_run.bin"   "%BUILD%\fs\BIN\RUN.BIN"       >nul || goto fail
copy /Y "%BUILD%\app_timer.bin" "%BUILD%\fs\BIN\DRIVERS\TIMER.BIN" >nul || goto fail
copy /Y "%BUILD%\app_net.bin"   "%BUILD%\fs\BIN\DRIVERS\NET.BIN"   >nul || goto fail

powershell -NoProfile -Command "[IO.File]::WriteAllText('%BUILD%\fs\USER\README.TXT', 'Welcome to /user - the console starts here.\r\nType help for available commands.\r\n')"

echo [6/7] Creating FAT32 volume at LBA 160...
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%tools\mkfat32.ps1" -Root "%BUILD%\fs" -Output "%BUILD%\fs.img" -FSLba 160 || goto fail

echo [7/7] Assembling os.img...
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%tools\build_image.ps1" -Boot0 "%BUILD%\boot0.bin" -Stage2 "%BUILD%\stage2.bin" -FileSystem "%BUILD%\fs.img" -Output "%BUILD%\os.img" -FSLba 160 || goto fail

echo.
echo Done: %BUILD%\os.img
echo Kernel: %BUILD%\KERNEL.ELF (loaded by stage 2 from /KERNEL.ELF)
exit /b 0

:fail
echo.
echo BUILD FAILED
exit /b 1

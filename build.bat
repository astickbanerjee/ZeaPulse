@echo off
setlocal
if not exist build mkdir build

echo Compiling ZeaPulse resources...
windres src\resource.rc -O coff -o build\resource.o
if errorlevel 1 exit /b 1

echo Building ZeaPulse GUI...
gcc -Wall -Wextra -O2 src\network_monitor_gui.c build\resource.o -o build\ZeaPulse.exe -mwindows -liphlpapi -lws2_32 -ldwmapi -lgdi32 -luser32
if errorlevel 1 exit /b 1

echo Building ZeaPulse CLI...
gcc -Wall -Wextra -O2 src\network_monitor_cli.c -o build\ZeaPulse-CLI.exe -liphlpapi -lws2_32
if errorlevel 1 exit /b 1

echo Build complete! Binaries are in build\

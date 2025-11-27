@echo off
REM Build script for MIDI Monitor on Windows
REM Requires MinGW or MSYS2 with g++

echo Building MIDI Monitor for Windows...

g++ -Wall -Wextra -O2 -std=c++11 -o midime.exe midi_monitor_windows.cpp -lwinmm

if %ERRORLEVEL% EQU 0 (
    echo Build successful! Run midime.exe to use the program.
) else (
    echo Build failed! Make sure you have g++ installed (MinGW or MSYS2).
    exit /b 1
)



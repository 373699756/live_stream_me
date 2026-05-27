@echo off
REM Simple build and run script for H264LiveStreamSource tests (Windows)

echo Building H264LiveStreamSource tests...
echo ======================================

REM Check if g++ is available
where g++ >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: g++ compiler not found in PATH!
    echo Please install MinGW or another C++ compiler.
    pause
    exit /b 1
)

REM Create a simple test executable
g++ -std=c++11 -Wall -g -I.. -I../hisi_inc -I../3rdparty/include ^
    -o test_h264.exe simple_test.cpp ^
    -lpthread

if %errorlevel% equ 0 (
    echo Build successful!
    echo.
    echo Running tests...
    echo =================
    test_h264.exe
) else (
    echo Build failed!
    pause
    exit /b 1
)

pause
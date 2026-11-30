@echo off
setlocal
cd /d "%~dp0"
title Digital Library - Build and Run

echo ======================================================
echo   DIGITAL LIBRARY - Native C++ GUI Build

echo ======================================================
echo.

where g++ >nul 2>nul
if not errorlevel 1 goto MINGW
where cl >nul 2>nul
if not errorlevel 1 goto MSVC

echo [ERROR] No C++ compiler found.
echo Install MSYS2 MinGW-w64, then add its UCRT64 bin folder to PATH:
echo   C:\msys64\ucrt64\bin
echo Alternative: Open this BAT from a Visual Studio Developer Command Prompt.
echo.
pause
exit /b 1

:MINGW
echo [1/2] Compiling using g++ (MinGW-w64)...
"C:\msys64\ucrt64\bin\g++.exe" -std=c++17 -O2 -Wall -Wextra -municode -mwindows main.cpp LibraryEngine.cpp -o DigitalLibrary.exe -lcomctl32 -lcomdlg32 -lshell32 -luxtheme -lgdi32 -luser32
if errorlevel 1 goto BUILDFAILED
goto SUCCESS

:MSVC
echo [1/2] Compiling using Microsoft Visual C++...
cl /nologo /EHsc /std:c++17 /O2 /utf-8 /DUNICODE /D_UNICODE main.cpp LibraryEngine.cpp /Fe:DigitalLibrary.exe /link /SUBSYSTEM:WINDOWS comctl32.lib comdlg32.lib shell32.lib uxtheme.lib gdi32.lib user32.lib
if errorlevel 1 goto BUILDFAILED
goto SUCCESS

:BUILDFAILED
echo.
echo [ERROR] Build failed. Check the compiler output above.
pause
exit /b 1

:SUCCESS
echo [2/2] Starting the Digital Library application...
echo.
start "" "%~dp0DigitalLibrary.exe"
echo Build successful!
pause

@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 (
  echo Install MinGW-w64 g++ and add it to PATH first.
  pause
  exit /b 1
)
g++ -std=c++17 -O2 -Wall -Wextra LibraryEngine.cpp tests\test_engine.cpp -o engine_tests.exe
if errorlevel 1 (
  echo Compilation error.
  pause
  exit /b 1
)
engine_tests.exe
pause

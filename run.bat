@REM del *.exe
@REM del *.obj

@REM gcc main.c analyzer.c -o analyzer

@REM analyzer.exe

@echo off
setlocal
cd /d "%~dp0"
for %%d in (include src app tests examples build) do if not exist %%d mkdir %%d
for %%f in (analyzer.h text_analysis.h file_info.h report.h) do if exist %%f move /Y %%f include >nul
for %%f in (analyzer.c text_analysis.c file_info.c report.c) do if exist %%f move /Y %%f src >nul
if exist main.c move /Y main.c app >nul
if exist test_main.c move /Y test_main.c tests >nul
if exist sample.txt move /Y sample.txt examples >nul

where gcc >nul 2>nul || (echo gcc not found. Install MinGW-w64 and add it to PATH. & goto :fail)
set FLAGS=-std=c11 -Wall -Wextra -Iinclude -D__USE_MINGW_ANSI_STDIO=1
set LIB=src/analyzer.c src/text_analysis.c src/file_info.c src/report.c

echo Building...
gcc %FLAGS% %LIB% app/main.c -o build/file-analyzer.exe || goto :fail
gcc %FLAGS% %LIB% tests/test_main.c -o build/tests.exe || goto :fail

echo Running tests...
pushd build
tests.exe || (popd & goto :fail)
popd

echo.
if "%~1"=="" (build\file-analyzer.exe examples\sample.txt) else (build\file-analyzer.exe %*)
pause
exit /b

:fail
echo FAILED
pause
exit /b 1


@echo off
setlocal
set "GAME_TITLE=Dead or Alive 3"
set "GAME_XBE=default.xbe"
set "GAME_EXE=DOA3"
title %GAME_TITLE% - Build
cd /d "%~dp0"
echo.
echo   %GAME_TITLE% - build
echo   ================================================
echo.

set "PF86=%ProgramFiles(x86)%"
set "VSINST=%PF86%\Microsoft Visual Studio\Installer"
set "VSWHERE=%VSINST%\vswhere.exe"
set "OUT=%CD%\out\build\release"

rem the game: the USA release in assets (DOA3.exe), the European one in assets_eu (DOA3EU.exe), the DOA3++ mod in
rem assets_pp (DOA3PP.exe), or several of them
if not exist assets\%GAME_XBE% if not exist assets_eu\%GAME_XBE% if not exist assets_pp\%GAME_XBE% goto :nogame

rem the SDK: cloned and patched by tools\setup_sdk.cmd on the first build
if not exist sdk\cmake\XbeRecomp.cmake (
    echo [0/3] SDK
    call tools\setup_sdk.cmd || goto :fail
)

rem toolchain
echo [1/3] Toolchain
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
    echo       Visual Studio with the C++ workload was not found.
    echo       Install Visual Studio Community and tick "Desktop development with C++".
    goto :fail
)
call :setuptools
rem CI is set on GitHub Actions: no prompts there.
if not defined TOOLS_OK if defined CI goto :byhand
if not defined TOOLS_OK (
    choice /c YN /n /m "      Let Visual Studio install the missing components? [Y/N] "
    if errorlevel 2 goto :byhand
    echo       Close Visual Studio if it is open, it will be shut down anyway.
    echo       Installing. Accept the admin prompt, then wait for the installer.
    powershell -NoProfile -Command "Start-Process -Verb RunAs -Wait -FilePath '%VSINST%\setup.exe' -ArgumentList 'modify','--installPath','%VSDIR%','--add','Microsoft.VisualStudio.Component.VC.Llvm.Clang','--add','Microsoft.VisualStudio.Component.VC.Llvm.ClangToolset','--add','Microsoft.VisualStudio.Component.VC.CMake.Project','--passive','--norestart','--force'"
    echo       Press a key once the Visual Studio Installer window has closed.
    pause >nul
    call :setuptools
    if not defined TOOLS_OK goto :byhand
)
for /f "tokens=*" %%v in ('clang++ --version ^| findstr /i version') do echo       %%v

rem symbols
echo [2/3] XDK symbols
cmake --preset release >nul || goto :fail
echo       config\game.toml, game_eu.toml and game_pp.toml, as tools\make_config.py wrote them

rem game
echo [3/3] Game code
echo       first build recompiles %GAME_XBE%, expect 30 to 90 minutes ...
cmake --build out\build\release || goto :fail

echo.
echo   %GAME_TITLE% built.
if exist assets\%GAME_XBE% echo   out\build\release\%GAME_EXE%.exe (USA)
if exist assets_eu\%GAME_XBE% echo   out\build\release\%GAME_EXE%EU.exe (Europe)
if exist assets_pp\%GAME_XBE% echo   out\build\release\%GAME_EXE%PP.exe (DOA3++)
echo.
if defined CI exit /b 0
set "PLAY=%GAME_EXE%"
if not exist assets\%GAME_XBE% set "PLAY=%GAME_EXE%EU"
if not exist assets\%GAME_XBE% if not exist assets_eu\%GAME_XBE% set "PLAY=%GAME_EXE%PP"
choice /c YN /n /m "  Play now? [Y/N] "
if not errorlevel 2 (start "" /d "%OUT%" "%OUT%\%PLAY%.exe") else (pause)
exit /b 0

rem helpers
:setuptools
set TOOLS_OK=
set MISSING=
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul
set "VSCMAKE=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%VSCMAKE%\CMake\bin;%VSCMAKE%\Ninja;%VSDIR%\VC\Tools\Llvm\x64\bin;%PATH%"
if exist "%ProgramFiles%\LLVM\bin\clang++.exe" set "PATH=%ProgramFiles%\LLVM\bin;%PATH%"
where clang++ >nul 2>nul || set MISSING=%MISSING% clang++
where cmake   >nul 2>nul || set MISSING=%MISSING% cmake
where ninja   >nul 2>nul || set MISSING=%MISSING% ninja
where git     >nul 2>nul || set MISSING=%MISSING% git
if defined MISSING (
    echo       missing:%MISSING%
    exit /b 0
)
set TOOLS_OK=1
exit /b 0

:byhand
echo.
echo       Install by hand, then run this again:
echo         clang++ / cmake / ninja  -  Visual Studio Installer, Modify, Individual
echo                                     components: "C++ Clang tools for Windows"
echo                                     and "C++ CMake tools for Windows"
echo         git                      -  https://git-scm.com/download/win
goto :fail

:nogame
echo   Put the full game files in a folder here first:
echo     %CD%\assets      for the USA release
echo     %CD%\assets_eu   for the European release
echo     %CD%\assets_pp   for the DOA3++ mod (its files, with the European game's other files)
echo   It needs %GAME_XBE% with the game's other files beside it.
goto :fail

:fail
echo.
echo   BUILD FAILED. Read the last message above.
echo.
if not defined CI pause
exit /b 1

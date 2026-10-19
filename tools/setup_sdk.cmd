@echo off
rem Downloads and patches the Xbox XBE Recomp SDK used by this project.
rem  1. clones XboxXBERecomp into sdk\ and checks out the pinned commit
rem  2. applies patches\xboxxberecomp-99078b1.patch (XDK 3925 support and runtime fixes for DOA3)
rem The SDK is built together with the game by build.bat (CMake includes sdk\cmake\XbeRecomp.cmake).
rem Usage: tools\setup_sdk.cmd

setlocal
set "ROOT=%~dp0.."
set "SDK=%ROOT%\sdk"
set "COMMIT=99078b119b5d5e0d1d6afb1390e29437c0c984c0"
set "PATCH=%ROOT%\patches\xboxxberecomp-99078b1.patch"

if not exist "%SDK%\cmake\XbeRecomp.cmake" (
    echo [1/2] Cloning XboxXBERecomp...
    git clone https://github.com/TGP482/XboxXBERecomp "%SDK%" || exit /b 1
    git -C "%SDK%" checkout --quiet %COMMIT% || exit /b 1
) else (
    echo [1/2] XboxXBERecomp already cloned.
)

echo [2/2] Applying the DOA3 patch...
git -C "%SDK%" apply --reverse --check --ignore-whitespace "%PATCH%" >nul 2>&1
if not errorlevel 1 (
    echo        already applied.
) else (
    git -C "%SDK%" apply --ignore-whitespace "%PATCH%" || exit /b 1
)
echo Done.

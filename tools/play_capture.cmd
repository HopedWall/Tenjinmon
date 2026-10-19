@echo off
rem Plays the built game with frame captures on: press F3 to save the current frame (every draw, target, texture and
rem shader) to out\build\release\captures\<time>. The log also gets every line (logs\doa3.log).
setlocal
set "XBE_CAPTURE_DIR=captures"
set "XBE_LOG=1"
cd /d "%~dp0..\out\build\release"
start "" DOA3.exe

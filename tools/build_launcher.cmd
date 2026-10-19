@echo off
rem Builds the Tenjinmon launcher into build\launcher\Tenjinmon.exe.
rem Requires the .NET 9 SDK (winget install --id Microsoft.DotNet.SDK.9 -e).
setlocal
set "ROOT=%~dp0.."
dotnet publish "%ROOT%\launcher\Tenjinmon.Launcher.csproj" -c Release -o "%ROOT%\build\launcher"
if errorlevel 1 exit /b 1
echo.
echo Launcher built: %ROOT%\build\launcher\Tenjinmon.exe

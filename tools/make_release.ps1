# Packages a release: the launcher with the license and the README, nothing else. Releases carry no game data and no
# DOA3.exe (it contains code recompiled from the game): players build it from their own copy (README, Building).
# Writes build\release\Tenjinmon-<version>.zip; the version is the launcher project's <Version>.
# Requires the .NET 9 SDK.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$project = Join-Path $root 'launcher\Tenjinmon.Launcher.csproj'
$version = ([xml](Get-Content $project)).Project.PropertyGroup.Version | Where-Object { $_ } | Select-Object -First 1
if (-not $version) { throw "no <Version> in $project" }

$publish = Join-Path $root 'build\release\launcher'
$stage = Join-Path $root 'build\release\Tenjinmon'
Remove-Item -Recurse -Force $publish, $stage -ErrorAction SilentlyContinue
dotnet publish $project -c Release -o $publish
if ($LASTEXITCODE) { throw 'dotnet publish failed' }

New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item (Join-Path $publish 'Tenjinmon.exe') $stage
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'LICENSE.txt')
Copy-Item (Join-Path $root 'README.md') $stage

# only the files above: a stray DOA3.exe or game file would be a mistake
$allowed = 'Tenjinmon.exe', 'LICENSE.txt', 'README.md'
$extra = Get-ChildItem $stage -Recurse -File | Where-Object { $allowed -notcontains $_.Name }
if ($extra) { throw "unexpected files in the release: $($extra.Name -join ', ')" }

$zip = Join-Path $root "build\release\Tenjinmon-$version.zip"
Remove-Item -Force $zip -ErrorAction SilentlyContinue
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip
Write-Host "Release: $zip"

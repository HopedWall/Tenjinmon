# Converts the final.bmp of each frame capture to <out dir>\<capture>.png
param([string]$Out = (Join-Path (Split-Path $PSScriptRoot) '.local\frames'))
Add-Type -AssemblyName System.Drawing
$caps = Join-Path (Split-Path $PSScriptRoot) 'out\build\release\captures'
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($d in Get-ChildItem $caps -Directory) {
    $f = Join-Path $d.FullName 'final.bmp'
    if (-not (Test-Path $f)) { continue }
    $b = [System.Drawing.Image]::FromFile($f)
    $b.Save((Join-Path $Out ($d.Name + '.png')), [System.Drawing.Imaging.ImageFormat]::Png)
    $b.Dispose()
    Join-Path $Out ($d.Name + '.png')
}

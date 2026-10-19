# Runs the built game for a number of seconds with every log line written, takes a screenshot of the screen just
# before stopping it, and prints the end of its log.
#   powershell -File tools\run.ps1 [-Seconds 40] [-Lines 60] [-Shot path.png] [-Capture]
# -Capture captures a frame three seconds before the end into out\build\release\captures (every draw and target).
param([int]$Seconds = 40, [int]$Lines = 60, [string]$Shot = '', [switch]$Capture, [string]$CaptureAt = '')
$root = Split-Path $PSScriptRoot
$exe = Join-Path $root 'out\build\release\DOA3.exe'
$env:XBE_LOG = '1'
if ($Capture -or $CaptureAt) { $env:XBE_CAPTURE_DIR = 'captures'; $env:XBE_CAPTURE_AFTER = $(if ($CaptureAt) { $CaptureAt } else { [string]($Seconds - 3) }) }
$p = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -PassThru
if (-not $p.WaitForExit($Seconds * 1000)) {
    if ($Shot) {
        Add-Type -AssemblyName System.Windows.Forms, System.Drawing
        $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
        $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
        $bmp.Save($Shot, [System.Drawing.Imaging.ImageFormat]::Png)
        $g.Dispose(); $bmp.Dispose()
    }
    Stop-Process -Id $p.Id -Force
    'stopped after {0} s' -f $Seconds
} else {
    'exited 0x{0:X8}' -f $p.ExitCode
}
Get-Content (Join-Path (Split-Path $exe) 'logs\doa3.log') -Tail $Lines

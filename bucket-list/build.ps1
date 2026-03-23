# Build script for Windows (PowerShell)
$pioPath = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
if (-Not (Test-Path $pioPath)) {
    Write-Host "PlatformIO local installation not found. Trying 'pio' from PATH..." -ForegroundColor Yellow
    $pioExec = "pio"
} else {
    $pioExec = $pioPath
}

Write-Host "Running PlatformIO Build..." -ForegroundColor Cyan
& $pioExec run

if ($LASTEXITCODE -eq 0) {
    if (Test-Path ".pio\build\m5stack-cardputer\firmware.bin") {
        Copy-Item ".pio\build\m5stack-cardputer\firmware.bin" "BucketList.bin" -Force
        Write-Host "Build successful! Firmware copied to BucketList.bin" -ForegroundColor Green
    } else {
        Write-Host "Build finished but firmware.bin was not found in the expected location." -ForegroundColor Yellow
    }
} else {
    Write-Host "Build failed with exit code $LASTEXITCODE" -ForegroundColor Red
    exit $LASTEXITCODE
}

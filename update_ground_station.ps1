# Updates the NodeMCU ground station over its own Wi-Fi (no USB / no bridge).
#   1. Build the firmware: Arduino IDE > Sketch > Export Compiled Binary, and copy the
#      .bin to firmware_bin\ground_station_nodemcu.bin
#   2. Power the ground station and join this PC to its Wi-Fi network ACCEL-xxxx
#      (password = WIFI_AP_PASSWORD in ground_station\secrets.h).
#   3. Run:  powershell -ExecutionPolicy Bypass -File .\update_ground_station.ps1
#      It asks for the update password (the same Wi-Fi password), or pass -Password.
# If Windows Firewall asks about python3.exe, allow it on private networks
# (the board connects back to the PC to fetch the file).

param([string]$Password)
$ErrorActionPreference = 'Stop'
$bin    = Join-Path $PSScriptRoot 'firmware_bin\ground_station_nodemcu.bin'
$core   = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp8266'
$python = Join-Path $core 'tools\python3\3.7.2-post1\python3.exe'
$espota = Join-Path $core 'hardware\esp8266\3.1.2\tools\espota.py'
$ip     = '192.168.4.1'

foreach ($f in $bin, $python, $espota) {
  if (-not (Test-Path $f)) { Write-Host "Missing: $f" -ForegroundColor Red; exit 1 }
}
if (-not $Password) { $Password = Read-Host 'Update password (WIFI_AP_PASSWORD from secrets.h)' }

Write-Host "Checking that the ground station is reachable at $ip ..."
if (-not (Test-Connection -ComputerName $ip -Count 2 -Quiet)) {
  Write-Host "Can't reach $ip. Is this PC connected to the ACCEL-xxxx Wi-Fi?" -ForegroundColor Red
  exit 1
}

Write-Host "Uploading $(Split-Path $bin -Leaf) over Wi-Fi (takes ~30 s)..."
& $python -I $espota -i $ip -p 8266 "--auth=$Password" -f $bin -r
if ($LASTEXITCODE -eq 0) {
  Write-Host "Done. The ground station restarts with the new firmware." -ForegroundColor Green
  Write-Host "Open http://192.168.4.1 to see the console. Reconnect to your normal Wi-Fi afterwards."
} else {
  Write-Host "Upload failed (exit $LASTEXITCODE). Check the password and the firewall prompt." -ForegroundColor Red
}

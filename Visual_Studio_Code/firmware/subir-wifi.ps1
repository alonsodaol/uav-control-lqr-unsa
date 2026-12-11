param([Parameter(Mandatory=$true)][string]$IpPlaca)
$ErrorActionPreference='Stop'
if ($IpPlaca -notmatch '^([0-9]{1,3}\.){3}[0-9]{1,3}$') { throw 'Introduce la IPv4 del ESP32' }
& "$PSScriptRoot/banco-s3.ps1"
$clave=(Get-Content -LiteralPath "$PSScriptRoot/ota-clave.txt" -Raw).Trim()
Invoke-WebRequest -UseBasicParsing -Uri "http://${IpPlaca}:8080/firmware" -Method Post -Headers @{'X-UAV-Key'=$clave} -ContentType 'application/octet-stream' -InFile 'C:/ALONSO/uav-build-lqr/uav_banco.bin' -TimeoutSec 180 | Select-Object -ExpandProperty Content

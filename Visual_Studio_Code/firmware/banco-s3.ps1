param([string]$Puerto)
$ErrorActionPreference = 'Stop'
. 'C:/Espressif/tools/Microsoft.v5.5.6.PowerShell_profile.ps1'
$env:IDF_TARGET = 'esp32s3'
$carpetaBuild = 'C:/ALONSO/uav-build-lqr'
Push-Location $PSScriptRoot
try {
    $opciones = @('-B', $carpetaBuild, '-D', 'SDKCONFIG=sdkconfig.s3')
    if ($Puerto) {
        idf.py @opciones -p $Puerto flash monitor
    } else {
        idf.py @opciones build
    }
    if ($LASTEXITCODE -ne 0) { throw "ESP-IDF terminó con código $LASTEXITCODE" }
} finally {
    Pop-Location
}


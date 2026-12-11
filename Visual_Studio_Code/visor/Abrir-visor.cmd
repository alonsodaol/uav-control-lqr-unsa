@echo off
cd /d "%~dp0"
powershell -NoProfile -Command "try { $r=Invoke-WebRequest -UseBasicParsing 'http://127.0.0.1:8083/' -TimeoutSec 2; if ($r.Content.Contains('poseUAV')) {exit 0} } catch {} ; exit 1"
if not errorlevel 1 goto abrir
start "Servidor del visor LQR" /min node servidor.cjs
timeout /t 2 /nobreak >nul
:abrir
start "" http://127.0.0.1:8083/


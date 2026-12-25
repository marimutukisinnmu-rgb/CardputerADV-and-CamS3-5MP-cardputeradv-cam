@echo off
setlocal
cd /d "%~dp0CardputerADV"
where pio >nul 2>nul
if errorlevel 1 (echo PlatformIO CLI pio was not found.& pause & exit /b 1)
echo Uploading Cardputer ADV to COM3...
pio run -e cardputer_adv -t upload --upload-port COM3
if errorlevel 1 (echo Upload failed.& pause & exit /b 1)
echo Cardputer ADV upload complete.
pause

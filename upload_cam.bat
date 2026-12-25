@echo off
setlocal
cd /d "%~dp0CamS3-5MP"
where pio >nul 2>nul
if errorlevel 1 (echo PlatformIO CLI pio was not found.& pause & exit /b 1)
echo Uploading CamS3-5MP to COM4...
pio run -e cams3_5mp -t upload --upload-port COM4
if errorlevel 1 (echo Upload failed. If needed, enter download mode and retry.& pause & exit /b 1)
echo CamS3-5MP upload complete.
pause

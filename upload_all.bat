@echo off
setlocal
echo Cardputer ADV: COM3 / CamS3-5MP: COM4
call "%~dp0upload_cardputer.bat"
if errorlevel 1 exit /b 1
call "%~dp0upload_cam.bat"
if errorlevel 1 exit /b 1
echo Both uploads completed.
pause

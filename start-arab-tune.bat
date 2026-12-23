@echo off
cd /d "%~dp0"
start "" /b node server.js
timeout /t 1 /nobreak >nul
if exist "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" (
  start "" "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" --app=http://127.0.0.1:4173 --window-size=980,760
) else if exist "%ProgramFiles%\Google\Chrome\Application\chrome.exe" (
  start "" "%ProgramFiles%\Google\Chrome\Application\chrome.exe" --app=http://127.0.0.1:4173 --window-size=980,760
) else (
  start "" http://127.0.0.1:4173
)

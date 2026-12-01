@echo off
rem Abre el Estudio de juegos en Chrome (o Edge si no hay Chrome).
rem Hay que abrirlo asi -en el navegador- y no dentro de VS Code: dentro de VS Code
rem los botones "Abrir" y "Guardar" no pueden tocar los archivos del proyecto.
set "ESTUDIO=%~dp0estudio_juegos.html"
set "CHROME=%ProgramFiles%\Google\Chrome\Application\chrome.exe"
if not exist "%CHROME%" set "CHROME=%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe"
if not exist "%CHROME%" set "CHROME=%LocalAppData%\Google\Chrome\Application\chrome.exe"
if exist "%CHROME%" (
    start "" "%CHROME%" --new-window "%ESTUDIO%"
) else (
    start "" msedge --new-window "%ESTUDIO%"
)

@echo off
chcp 65001 >nul
python "%~dp0server.py" 8080
pause

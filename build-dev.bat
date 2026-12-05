@echo off
rem build-dev.bat - Build de prueba: muestra la contraseña del puzzle actual y F9 salta.
rem Nunca se usa para Releases. Acepta flags extra: build-dev.bat -DFORZAR_OSCURO
setlocal
cd /d "%~dp0"
set DD_SALIDA=DetectiveDigital-dev.exe
call "%~dp0build.bat" -DDEV %*
exit /b %errorlevel%

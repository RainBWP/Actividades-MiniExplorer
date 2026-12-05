@echo off
rem build.bat - Compila "Detective Digital" en un solo .exe estático (gcc MinGW-w64)
rem Uso: build.bat [flags extra para gcc]   (build-dev.bat agrega -DDEV)
setlocal enabledelayedexpansion
cd /d "%~dp0"

where gcc >nul 2>nul
if errorlevel 1 (
    echo [X] No se encontro gcc. Instala MSYS2 ^(https://www.msys2.org^) y ejecuta:
    echo     pacman -S mingw-w64-ucrt-x86_64-gcc
    echo     y agrega C:\msys64\ucrt64\bin al PATH. Tambien sirve WinLibs ^(https://winlibs.com^).
    exit /b 1
)

if "%DD_SALIDA%"=="" set DD_SALIDA=DetectiveDigital.exe
if not exist build mkdir build

rem Fuentes opcionales: empotra fonts\SofiaSans*.ttf (sin cursivas) si existen.
rem Se generan desde los .woff2 con fonts\convertir.py (ver README).
> build\fuentes_gen.rc echo /* Generado por build.bat: fuentes Sofia Sans empotradas */
set /a ID=300
set /a NFUENTES=0
for %%f in (fonts\SofiaSans*.ttf) do (
    echo %%~nf | findstr /i "Italic" >nul
    if errorlevel 1 (
        set /a ID+=1
        set /a NFUENTES+=1
        >> build\fuentes_gen.rc echo !ID! FUENTE "fonts/%%~nxf"
    )
)
if !NFUENTES! gtr 0 (
    echo Fuentes empotradas: !NFUENTES!
) else (
    echo No hay fonts\SofiaSans*.ttf: se usara Segoe UI.
)

windres -i src\recursos.rc -o build\recursos.o --include-dir src --include-dir build
if errorlevel 1 (
    echo [X] Error al compilar recursos.rc
    exit /b 1
)

gcc -std=c11 -municode -mwindows -static -O2 -s -Wall -Wextra -DUNICODE -D_UNICODE %* ^
    src\main.c src\ui.c src\puzzles.c src\progreso.c src\util.c build\recursos.o ^
    -o build\%DD_SALIDA% ^
    -lshell32 -lole32 -luuid -lcomctl32 -lgdi32 -lbcrypt -lshlwapi
if errorlevel 1 (
    echo [X] Error al compilar
    exit /b 1
)

del build\recursos.o >nul 2>nul
echo Listo: build\%DD_SALIDA%
exit /b 0

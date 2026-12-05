# Detective Digital

App de Windows para la clase de computación (módulo Windows 10). El alumno resuelve 16 casos usando herramientas reales de Windows: el Explorador, el Bloc de notas, Paint, la Calculadora, el Administrador de tareas, la Papelera, Propiedades y Configuración. Cada caso esconde una contraseña y da una letra. Con las 16 letras se forma la frase final, y después hay 4 bonus.

## Descargar

La versión lista para usar está en **Releases** (`DetectiveDigital.exe`). GitHub la compila sola con cada push a `main` ([.github/workflows/release.yml](.github/workflows/release.yml)) y la publica como **v1.1** (la v1.0 queda en Releases como versión anterior). También se puede lanzar a mano desde la pestaña **Actions** → "compilar y publicar" → **Run workflow**.

## Compilar

1. Instala gcc (MinGW-w64):
   - **MSYS2**: instala desde https://www.msys2.org, abre "MSYS2 UCRT64" y ejecuta `pacman -S mingw-w64-ucrt-x86_64-gcc`. Luego agrega `C:\msys64\ucrt64\bin` al `PATH`.
   - **WinLibs**: descarga desde https://winlibs.com, descomprime y agrega su carpeta `bin` al `PATH`.
2. Ejecuta `build.bat`. Genera `build\DetectiveDigital.exe`, un solo archivo estático que no necesita instalarse.
3. `build-dev.bat` genera `build\DetectiveDigital-dev.exe` para probar: muestra la contraseña del puzzle en el encabezado y **F9** salta el puzzle. Nunca lo repartas a los alumnos; Releases siempre usa `build.bat`.

Las fuentes Sofia Sans ya vienen convertidas en `fonts/*.ttf` y se empotran en el `.exe`. Si no están, la app usa Segoe UI. Para regenerarlas desde los `.woff2`:

```
pip install fonttools brotli ttfautohint-py
python fonts/convertir.py
```

## Usar

1. El alumno abre `DetectiveDigital.exe`, escribe su nombre y presiona **empezar**.
2. La app crea su carpeta del caso en Documentos (`Caso_<nombre>_<código>`); el botón **abrir carpeta del caso** la abre en el Explorador.
3. En cada puzzle lee la instrucción, investiga con Windows, escribe la contraseña y presiona **comprobar**. Las contraseñas no distinguen mayúsculas, acentos ni espacios, y cambian en cada partida (también la frase final), así que no sirve pasarse las respuestas entre alumnos.
4. Si se atora, la **pista 1** se activa a los 5 minutos y la **pista 2** a los 10. El tiempo solo cuenta mientras el puzzle está abierto.
5. Al terminar los 16 puzzles escribe la frase final. La pantalla de resultados muestra el tiempo, las pistas y los fallos de cada puzzle, y guarda `resultado_<nombre>.txt` en el Escritorio.
6. Desde resultados puede hacer los **bonus** en cualquier orden.
7. El avance se guarda solo: si cierra la app, al volver a escribir su nombre aparece **continuar**.

## Modo maestro

En la ventana de la app presiona **Ctrl+Shift+M** y escribe el PIN del maestro (lo define `PIN_MAESTRO` en [src/contenido.h](src/contenido.h); cámbialo ahí si lo necesitas y vuelve a compilar).

- La tabla muestra, para cada puzzle y bonus, el tiempo, las pistas, los fallos y el estado.
- **saltar puzzle actual**: el alumno recibe la letra y el puzzle queda como "saltado" (también en el resultado).
- **ver contraseña**: muestra la contraseña del puzzle actual. En el puzzle 11 muestra cómo renombrar cada foto.
- **reiniciar alumno**: borra los archivos del caso y el avance, y vuelve al inicio.

## Limpieza

- Todo lo que crea la app se anota en `%LOCALAPPDATA%\DetectiveDigital\manifest_<nombre>.txt`.
- **terminar y limpiar** (en resultados) borra solo eso. Si el alumno renombró un archivo del caso, la app lo reconoce por su contenido dentro de la misma carpeta.
- Nunca sobrescribe ni borra nada que no haya creado. Si un nombre ya existe, usa otro (`_2`, `_3`…). Si el alumno guardó archivos propios en la carpeta del caso, la carpeta se queda y la app lo avisa.
- Cerrar la app no borra nada: el alumno puede seguir otro día.
- `resultado_<nombre>.txt` se queda en el Escritorio después de limpiar.

## Notas para el salón

- Las carpetas se toman con `SHGetKnownFolderPath`, así que funcionan aunque Documentos esté en OneDrive. Las instrucciones usan el nombre que muestra el Explorador: "Documentos" en Windows en español.
- Si Windows Defender tiene activado el **acceso controlado a carpetas**, puede bloquear Documentos o el Escritorio. En ese caso la carpeta del caso se crea en Descargas y el resultado también se guarda ahí. Otra opción es permitir `DetectiveDigital.exe` en Defender.
- Si la Papelera no está disponible (por ejemplo, en una unidad de red), el puzzle 14 esconde el archivo en una carpeta oculta en lugar de mandarlo a la Papelera.
- En el puzzle 14, si el alumno **vacía** la Papelera antes de restaurar el archivo, usa el modo maestro para saltarlo.
- El puzzle 13 usa un segundo proceso de la misma app (se ve en el Administrador de tareas). Termina solo cuando se cierra la app.
- Algunos puzzles cambian un poco en Windows 11 (por ejemplo, el Bloc de notas ajusta las líneas solo); están pensados para Windows 10.
- El diseño sigue RainBW (`CLAUDE.md`) y respeta el modo claro u oscuro de Windows.
- Las decisiones que no venían en la especificación están en [DESIGN.md](DESIGN.md), sección 13.

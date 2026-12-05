# CLAUDE.md — Detective Digital

App educativa para clases de computación del CCLE (alumnos de 13 a 16 años, módulo Windows 10, semana 2). Carpeta del proyecto: `D:\Git\MiniExplorer`. La especificación funcional está en `DESIGN.md`: léela antes de cualquier cambio. Si algo choca, gana `DESIGN.md` en lo funcional y este archivo en lo técnico y visual.

## Base: Busca la Llave (actividad anterior)

Este proyecto es hermano de **Busca la Llave** (repo en `D:\Git\Encuentrame`). Ya resolvió muchos problemas; **reutiliza su código y su estructura** en vez de reescribir desde cero:

- `fonts/*.ttf` y `fonts/convertir.py` (TTF estáticos de Sofia Sans generados desde los .woff2, empotrados como recursos `FUENTE`).
- `build.bat` y `.github/workflows/release.yml` (compila en cada push a `main` y publica en Releases). Cambia el nombre del exe a `DetectiveDigital.exe`.
- De `ui.c` / `app.h`: macros `RB_*`, estructura `Tema` (`ui.t`), detección de tema claro/oscuro de Windows, barra de título oscura, carga de fuentes, `Ui_DibujarBoton`, campo de texto, chips de resaltado, barra de progreso, bloques invertidos.
- Manifiesto y limpieza, normalización de texto (mayúsculas, acentos, espacios), rutas con `SHGetKnownFolderPath`, envío a Papelera, respaldo cuando Defender bloquea carpetas (acceso controlado) y cuando la Papelera no existe.
- Modo maestro con Ctrl+Shift+M.
- README con las mismas secciones: Descargar, Compilar, Usar, Modo maestro, Limpieza, Notas para el salón.

Si copias un archivo, adáptalo; no dejes código muerto de Busca la Llave (drag and drop, calificación, código de verificación, etc.) que aquí no se usa.

## Stack (no cambiar)

- C11 puro + Win32 API + GDI. Sin frameworks de UI, sin C++, sin librerías externas.
- gcc de MSYS2 UCRT64 (`C:\msys64\ucrt64\bin` en el PATH). Verifica con `gcc --version`.
- Windows 10 x64. Un solo `.exe` estático, sin instalación.
- Flags: `-std=c11 -municode -mwindows -static -O2 -s -Wall -Wextra`. Sin warnings.
- Unicode en todo: wWinMain, funciones W, `UNICODE`/`_UNICODE`. Fuentes en UTF-8.
- Los .txt que genera la app van en UTF-8 con BOM (para que el Bloc de notas muestre bien los acentos).

## Estructura

```
src/
  main.c        entrada, ventana, bucle de mensajes, proceso hijo (--clave)
  app.h         macros RB_*, constantes, structs compartidos
  ui.c / ui.h   dibujo RainBW (reutilizado de Busca la Llave), pantallas
  puzzles.c/.h  generación y validación de cada puzzle
  progreso.c/.h progreso, resultados, manifiesto, limpieza
  util.c/.h     normalizar texto, BMP con GDI, fechas de archivo, rutas conocidas
  contenido.h   TODOS los textos, contraseñas, pistas y "¿sabías que?"
  recursos.rc   ícono, manifiesto (DPI Per-Monitor V2, Common Controls v6), fuentes
fonts/          ttf + convertir.py (de Busca la Llave)
build.bat       build normal
build-dev.bat   build con -DDEV
.github/workflows/release.yml
```

## Diseño: RainBW traducido a GDI

Plano, mucho contraste, solo 4 colores, tipografía pesada, todo recto, sin sombras. Referencia completa: `rainbw-tokens.json` y el `claude.md` de Busca la Llave. No inventes colores, fuentes, radios ni efectos.

**Colores** (nunca un `RGB()` suelto en el dibujo; usa `ui.t`):

| Token | Macro | Valor |
| --- | --- | --- |
| negro | `RB_NEGRO` | `RGB(0x00,0x00,0x00)` |
| amarillo | `RB_AMARILLO` | `RGB(0xFF,0xE1,0x00)` |
| blanco | `RB_BLANCO` | `RGB(0xFF,0xFF,0xFF)` |
| gris | `RB_GRIS` | `RGB(0x74,0x74,0x74)` |

- Semánticos en `ui.t`: `texto`, `fondo`, `acento` (blanco, borde de botones), `deshab` (gris).
- El tema sigue a Windows (`AppsUseLightTheme`), en vivo con `WM_SETTINGCHANGE "ImmersiveColorSet"`. Claro: fondo amarillo, texto negro. Oscuro: al revés. `-DFORZAR_CLARO` / `-DFORZAR_OSCURO` para probar.
- Gris solo para deshabilitado o pendiente, nunca como texto secundario.
- El éxito no es verde: es un bloque invertido (fondo `texto`, letra `fondo`).

**Tipografía** (dibujar con `ANTIALIASED_QUALITY`, nunca ClearType; respaldo Segoe UI Black / Segoe UI). Ventana 900×640 lógicos, escalada por DPI:

| Uso | Fuente | Tamaño / peso |
| --- | --- | --- |
| Título del header | Sofia Sans ExtraBlack | 58 / 1000, MAYÚSCULAS |
| Kicker | Sofia Sans | 20 / 400 |
| Subtítulo del header | Sofia Sans Condensed | 21 / 400 |
| h1 / h2 / h3 | Sofia Sans Black | 34 / 26 / 21, 900 |
| Instrucción del puzzle | Sofia Sans Condensed | 28 (baja a 22 o 20 si no cabe) |
| Párrafo | Sofia Sans Condensed | 20 |
| Nota | Sofia Sans Condensed | 17 |
| Botón | Sofia Sans Condensed | 21 / 700 |
| Campo de texto | Sofia Sans Condensed | 26 |

**Minúsculas:** todo el texto que escribe la app va en minúsculas (botones, títulos, mensajes, pistas, "¿sabías que?", diálogos). Excepciones que conservan su forma: el título del header `DETECTIVE DIGITAL`, el título de la ventana `Detective Digital`, el contenido de los archivos que genera la app, nombres de archivo/rutas/carpetas tal como los muestra el Explorador, el nombre del alumno y las contraseñas mostradas en modo maestro o DEV.

**Componentes** (los de Busca la Llave):
- Header: banda invertida de 124 px. Kicker `acto 2 · puzzle 7 de 16`, título `DETECTIVE DIGITAL`, subtítulo con el nombre del puzzle. A la derecha, el cronómetro del puzzle (kicker `tiempo` + número grande).
- Botón owner-draw: borde 5 px `acento`, fondo `fondo`, texto `texto`; hover borde `texto`; deshabilitado gris con cursor de prohibido; foco contorno 2 px `acento` separado 2 px. Dentro de bloques invertidos conserva los colores de la página.
- Campo de texto: borde 5 px `acento` sobre `fondo`; con foco, contorno 2 px `texto`.
- Resaltado `*texto*` en instrucciones y pistas: chip invertido (úsalo para nombres de archivo, carpetas y atajos como `*ctrl+fin*`).
- Progreso de los 16 puzzles: hecho = relleno `texto`; actual = borde 5 px `texto`; pendiente = borde 3 px gris.
- Mensajes: "casi" en caja con borde 5 px `acento`; acierto en bloque invertido con la letra ganada y el "¿sabías que?".
- Iconos de trazo redondeado en `texto` (lupa, carpeta, palomita). Nunca emoji.
- Ícono de la app: cuadrado recto `#ffe100` con una lupa negra.

## Reglas

- Textos de interfaz SOLO en `contenido.h`, ya en minúsculas.
- Comentarios breves en español.
- Rutas de usuario siempre con `SHGetKnownFolderPath`. Nunca rutas fijas.
- Nunca borrar ni sobrescribir nada que la app no haya creado.
- `-DDEV`: muestra la contraseña del puzzle actual y permite saltar con F9. Nunca en el build normal ni en Releases.
- No agregues funciones que no estén en DESIGN.md. Si algo no está definido, elige lo más simple y anótalo en "Decisiones tomadas" de DESIGN.md.

## MCPs

- **Microsoft Learn**: confirma firmas y comportamiento de cada función Win32 nueva antes de usarla. No inventes APIs.
- **Windows-MCP**: para probar la app de verdad (abrirla, resolver puzzles, revisar el Explorador, Paint, Administrador de tareas). Deja la PC como estaba: si activas "elementos ocultos" o "extensiones" para probar, regrésalos.
- **Figma**: opcional, solo si algo de RainBW no está en `rainbw-tokens.json` ni en el `claude.md` de Busca la Llave.

## Pruebas

- Por etapa: compilar sin warnings y probar lo hecho con el build DEV, en tema claro y oscuro.
- Al final: recorrer los 17 puzzles y los 4 bonus con el build normal; probar continuar partida, "empezar de nuevo", modo maestro y "terminar y limpiar" (que no quede nada de la app en Documentos).

## Git

- Misma estructura y estilo que Busca la Llave (README, .gitignore, workflow de Releases).
- No subir `build/` ni binarios (los `fonts/*.ttf` sí, como en el repo anterior).
- Commits pequeños por etapa, mensajes en español.
- No hagas push ni crees el repo remoto sin preguntar.

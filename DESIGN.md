# DESIGN.md — Detective Digital

Especificación completa de la app. Si algo no está aquí, decide lo más simple que respete este documento y anótalo en la sección "Decisiones tomadas" al final. No inventes funciones extra.

## 1. Qué es

App de escritorio para Windows 10 (C + Win32) que se usa en una clase de computación con alumnos de 13 a 16 años (CCLE, módulo Windows 10, semana 2). Es un juego de puzzles: la app crea archivos y carpetas reales en la PC, y el alumno usa herramientas nativas de Windows (Explorador, Bloc de notas, Paint, Calculadora, Administrador de tareas, Papelera, Propiedades, Configuración) para encontrar contraseñas y escribirlas en la app.

- Duración objetivo: unas 2 horas.
- No hay calificación. Solo se registra **tiempo** y **pistas usadas** por puzzle (y número de intentos fallidos, solo como dato).
- No hay mascota, asistente ni personaje guía. La app es directa: título del puzzle, instrucción, campo de contraseña, pistas.
- Todos los textos en español de México.

## 2. Flujo general

1. **Inicio**: el alumno escribe su nombre (obligatorio, 2-30 caracteres; se limpia para usarlo en nombres de archivo).
   - Si ya hay progreso guardado con ese nombre en esta PC: preguntar "Continuar" o "Empezar de nuevo".
2. **Puzzles 1 a 16** en orden lineal (no se pueden saltar, salvo modo maestro).
3. **Puzzle 17 (meta)**: se muestran las 16 letras ganadas revueltas y hay que escribir la frase final.
4. **Pantalla de resultados**: tiempo total, tabla por puzzle (tiempo, pistas, intentos fallidos). Se guarda `resultado_<nombre>.txt` en el Escritorio.
5. **Bonus** (opcional, después de los resultados): 4 puzzles extra. Sus tiempos y pistas se agregan al resultado y se vuelve a guardar el .txt.
6. **Terminar**: botón "Terminar y limpiar" borra todo lo que creó la app (ver sección 8).

## 3. Pantalla de puzzle

- Header invertido (ver sección 10) con "Acto X · Puzzle N de 16", el título del puzzle y el cronómetro.
- Barra de progreso de los 16 puzzles.
- Instrucción del puzzle (texto grande, puede incluir la ruta de la carpeta del caso).
- Botón "Abrir carpeta del caso" (abre el Explorador en la carpeta del caso con ShellExecute). En puzzles donde la búsqueda ES el reto (ninguno por ahora) se podría ocultar; por defecto siempre visible.
- Campo de contraseña + botón "Comprobar" (Enter también comprueba).
- Zona de pistas: "Pista 1" y "Pista 2" como botones deshabilitados con cuenta regresiva ("Pista 1 en 3:12"). Se habilitan a los 5:00 y 10:00 de tiempo activo en ese puzzle. Al presionarlos se muestra el texto y se registra como usada.
- "Libreta" pequeña: letras ganadas hasta ahora (en el orden en que se ganaron, no revelan la frase porque la frase se arma revuelta en el puzzle 17).
- Cronómetro del puzzle visible y discreto.

Al acertar:
- Mensaje "Correcto" + la letra ganada + un recuadro "¿Sabías que...?" con el dato educativo del puzzle (sección 6).
- Botón "Siguiente puzzle".

Al fallar:
- Mensaje amable rotativo (elegido al azar de una lista): "Todavía no, sigue investigando", "Casi, revisa otra vez", "Esa no es, pero vas bien", "Intenta de otra forma". Nunca mensajes negativos.
- Se cuenta el intento fallido.

## 4. Comparación de contraseñas

Normalizar ambas cadenas antes de comparar:
- Quitar espacios al inicio, al final y en medio.
- Pasar a mayúsculas.
- Quitar acentos (Á→A, É→E, Í→I, Ó→O, Ú→U, Ü→U). La Ñ se deja como Ñ (ninguna contraseña la usa).

Ejemplos: " Murciélago " == "MURCIELAGO"; "detective digital" == "DETECTIVEDIGITAL".

## 5. Tiempo

- Por puzzle se cuenta **tiempo activo**: solo mientras la app está abierta y ese puzzle está en pantalla. Si la app se cierra y se reabre, el tiempo sigue desde donde iba.
- Las pistas dependen de ese tiempo activo.
- Tiempo total = suma de tiempos activos. También guardar fecha/hora de inicio y fin reales.

## 6. Puzzles

Convenciones:
- `CASO` = `<Documentos>\Caso_<NOMBRE>_<4 hex aleatorios>` (Documentos vía SHGetKnownFolderPath(FOLDERID_Documents), puede estar en OneDrive).
- Los archivos de cada puzzle se crean **al entrar a ese puzzle**, no todos al inicio. Al continuar una partida, si faltan archivos del puzzle actual, se regeneran.
- Imágenes: siempre BMP 24 bits generadas con GDI (texto dibujado en un DIB y guardado a disco). Texto con NONANTIALIASED_QUALITY donde se indique.
- "Letra" = letra que se gana al resolver. Las 16 letras forman la frase final.
- Las contraseñas de palabra, los números de 7, 9, 15 y 16 y la frase final se eligen al azar en cada partida (ver §13, decisiones 25 a 28). Las que aparecen abajo son las de la versión 1 y siguen valiendo para partidas guardadas con ella.

### Acto 1 — Explorador y Bloc de notas

**1. Hasta el fondo** · Letra D
- Crea `CASO\bitacora.txt`: ~2000 líneas de relleno (frases variadas de bitácora, no la misma repetida). Última línea: `Contraseña: ABISMO`.
- Instrucción: "Abre bitacora.txt. La contraseña está escondida en algún lugar del archivo."
- Contraseña: ABISMO
- Pista 1: "No todo está al principio." · Pista 2: "Ctrl+Fin te lleva directo al final del archivo."
- ¿Sabías que?: "Ctrl+Inicio y Ctrl+Fin funcionan en casi cualquier programa: Word, el navegador, Excel. Te ahorran mucho scroll."

**2. Horizonte** · Letra E
- Crea `CASO\nota_larga.txt`: primera línea `Esta nota parece vacía...`, segunda línea con 400 espacios seguidos de `HORIZONTE`.
- Instrucción: "Abre nota_larga.txt. Parece que no dice nada... ¿o sí?"
- Contraseña: HORIZONTE
- Pista 1: "Hay algo más allá de lo que alcanzas a ver." · Pista 2: "En el Bloc de notas: Formato > Ajuste de línea."
- ¿Sabías que?: "El Ajuste de línea hace que el texto largo se acomode al ancho de la ventana en vez de seguir de largo hacia la derecha."

**3. Sombras** · Letra T
- Crea carpeta `CASO\Privado` con atributo oculto y dentro `clave.txt` con `Contraseña: SOMBRA`.
- Instrucción: "En la carpeta del caso hay una carpeta que no quiere que la veas."
- Contraseña: SOMBRA
- Pista 1: "Algunas carpetas no se ven a simple vista." · Pista 2: "En el Explorador: Vista > activa Elementos ocultos."
- ¿Sabías que?: "Windows esconde muchas carpetas del sistema para que nadie las borre por accidente. Por eso están ocultas por defecto."

**4. Aguja en el pajar** · Letra E
- Crea `CASO\expediente.txt`: unas 3 páginas (~150 líneas) de texto tipo informe. Incluye señuelos: `llave: CANDADO`, `clav: PUERTA`, `clave secreta: no aquí`. Una sola vez exacta: `clave: BRUJULA`.
- Instrucción: "En expediente.txt está la contraseña justo después de la palabra «clave:». No hace falta leerlo todo."
- Contraseña: BRUJULA
- Pista 1: "No lo leas, búscalo." · Pista 2: "Presiona Ctrl+B (o Ctrl+F) y escribe clave:"
- ¿Sabías que?: "Ctrl+F (o Ctrl+B en algunos programas en español) busca texto en casi cualquier programa, incluso en páginas web."

**5. Conoce tu PC** · Letra C
- No crea archivos.
- Instrucción: "La contraseña es el nombre de esta computadora."
- Contraseña: valor real de GetComputerNameExW(ComputerNameDnsHostname).
- Pista 1: "Búscalo en Configuración > Sistema." · Pista 2: "Al final del menú: Acerca de > Nombre del dispositivo."
- ¿Sabías que?: "Cada computadora en una red tiene un nombre. Así se distinguen entre ellas, por ejemplo al compartir archivos o impresoras."

### Acto 2 — Propiedades y renombrar

**6. Evidencia corrupta** · Letra T
- Crea `CASO\evidencia.dat`: es un BMP válido (600x200, fondo blanco, texto negro grande `TORMENTA`) pero con extensión .dat.
- Instrucción: "evidencia.dat no se puede abrir. Alguien le cambió algo al nombre."
- Contraseña: TORMENTA
- Pista 1: "Windows no sabe con qué programa abrirlo." · Pista 2: "Activa Vista > Extensiones de nombre de archivo y cámbiala a .bmp."
- ¿Sabías que?: "La extensión (.txt, .bmp, .mp3) le dice a Windows con qué programa abrir un archivo. Si la cambias mal, el archivo no se daña, pero Windows ya no sabe qué hacer con él."

**7. Viaje en el tiempo** · Letra I
- Crea `CASO\carta_antigua.txt` (una carta corta sin la contraseña). Fecha de creación y modificación: 1998 (ej. 12/08/1998 10:30) con SetFileTime.
- Instrucción: "carta_antigua.txt es más vieja de lo que parece. La contraseña es el año en que se modificó."
- Contraseña: 1998
- Pista 1: "Los archivos guardan cuándo fueron creados y modificados." · Pista 2: "Clic derecho > Propiedades."
- ¿Sabías que?: "Cuando copias un archivo, Windows le pone fecha de creación nueva, pero conserva la de modificación."

**8. En orden** · Letra V
- Crea carpeta `CASO\Recuerdos` con 8 archivos `.txt` cuyo nombre empieza con una letra de `MARIPOSA` + guion + 3 hex aleatorios (ej. `M-7f3.txt`). Contenido: una frase corta de recuerdo.
- Fechas de modificación en orden ascendente según la palabra (M la más vieja, última A la más nueva), separadas por días. Los nombres no deben quedar en orden alfabético que revele la palabra.
- Instrucción: "En la carpeta Recuerdos, la primera letra de cada archivo forma una palabra si los acomodas en el orden en que fueron modificados."
- Contraseña: MARIPOSA
- Pista 1: "Usa la vista Detalles." · Pista 2: "Ordena por Fecha de modificación, del más viejo al más nuevo."
- ¿Sabías que?: "Puedes ordenar los archivos por nombre, fecha, tipo o tamaño dando clic en el encabezado de cada columna. Un segundo clic invierte el orden."

**9. Ceros y unos** · Letra E
- Crea `CASO\codigo.txt` con: `Mensaje interceptado: 01011010` y una línea "Está en binario."
- Contraseña: 90
- Pista 1: "Es un número en binario, el idioma de las computadoras." · Pista 2: "Calculadora > menú > Programador > selecciona BIN y escribe el número."
- ¿Sabías que?: "Las computadoras guardan todo con ceros y unos (bits). 8 bits forman un byte."

**10. Ruido** · Letra D
- Crea `CASO\mensaje.txt` con: `XMXUXRXCXIXEXLXAXGXOX` (y una línea arriba: "Transmisión con interferencia:").
- Contraseña: MURCIELAGO
- Pista 1: "Sobra una letra que se repite mucho." · Pista 2: "En el Bloc de notas: Ctrl+H, reemplaza X por nada."
- ¿Sabías que?: "Reemplazar (Ctrl+H) cambia todas las coincidencias de una vez. En Word funciona igual y ahorra muchísimo tiempo."

**11. Ordena el archivo** · Letra I
- Crea carpeta `CASO\Fotos_Viaje` con 5 BMP con nombres feos (ej. `IMG_20230714_093512.bmp`, `foto final (2).bmp`, `copia de copia.bmp`, `asdfgh.bmp`, `nueva.bmp`). Cada imagen muestra un número del 1 al 5 grande y un dibujo simple; ese número indica cuál debe ser.
- Instrucción: "Renombra las 5 fotos de Fotos_Viaje como Viaje_01.bmp, Viaje_02.bmp... según el número que tiene cada una. Cuando termines presiona Revisar."
- No tiene contraseña: en lugar del campo hay botón "Revisar". Verifica que existan exactamente `Viaje_01.bmp` a `Viaje_05.bmp` y que cada uno sea el archivo correcto (comparar contenido con el que generó la app, por hash o por un marcador en los bytes). Si algo falla, decir qué falta sin revelar la respuesta completa (ej. "Viaje_03.bmp no es la foto correcta").
- Pista 1: "F2 sirve para renombrar rápido." · Pista 2: "No borres el .bmp del final; si las extensiones están ocultas, no lo escribas."
- ¿Sabías que?: "Si seleccionas varios archivos y presionas F2, Windows les pone el mismo nombre con números: Viaje (1), Viaje (2)..."

### Acto 3 — Apps de Windows

**12. Fantasma** · Letra G
- Crea `CASO\blanco.bmp` (800x300). Fondo RGB(255,255,255). Texto `FANTASMA` grande en RGB(250,250,250), dibujado SIN antialiasing (NONANTIALIASED_QUALITY) para que sean exactamente dos colores.
- Instrucción: "blanco.bmp parece una hoja vacía, pero esconde algo."
- Contraseña: FANTASMA
- Pista 1: "Ábrela con Paint." · Pista 2: "Usa la cubeta de relleno con un color oscuro sobre el fondo."
- ¿Sabías que?: "La cubeta solo rellena los píxeles que son exactamente del mismo color. Por eso aparecen las letras, aunque a simple vista no se distingan."

**13. Proceso secreto** · Letra I
- No crea archivos. Al ABRIR la app (desde el inicio, no solo en este puzzle) se lanza una segunda copia de la app con `CreateProcess`: `<ruta del exe> --clave FARO`, sin ventana, que solo espera (Sleep en bucle o WaitForSingleObject). Se asigna a un Job Object con JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE para que muera si la app principal se cierra o truena. Si el proceso no existe al entrar al puzzle, se relanza.
- Instrucción: "La app dejó un proceso trabajando en segundo plano. Su contraseña está en cómo fue iniciado."
- Contraseña: FARO
- Pista 1: "Ctrl+Shift+Esc abre el Administrador de tareas. Ve a la pestaña Detalles." · Pista 2: "Clic derecho en los encabezados > Seleccionar columnas > activa Línea de comandos."
- ¿Sabías que?: "Muchos programas, como Chrome, abren varias copias de sí mismos en segundo plano. Por eso a veces ves el mismo programa muchas veces en el Administrador de tareas."

**14. Rescate** · Letra T
- Crea `CASO\rescate.txt` con `Contraseña: RESCATE` y lo manda a la Papelera con SHFileOperation (FO_DELETE, FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI).
- Instrucción: "Alguien borró rescate.txt de la carpeta del caso. Recupéralo."
- Contraseña: RESCATE
- Pista 1: "Lo borrado no siempre desaparece de inmediato." · Pista 2: "Abre la Papelera de reciclaje, clic derecho en el archivo > Restaurar."
- ¿Sabías que?: "Lo que borras va a la Papelera y se puede recuperar. Shift+Supr lo borra directo, sin pasar por la Papelera."

**15. ¿Qué día fue?** · Letra A
- Crea `CASO\diario.txt` (entrada de diario corta, sin contraseña) con fecha de creación y modificación 14/03/2019 18:45.
- Instrucción: "diario.txt se escribió un día especial. La contraseña es el día de la semana en que se modificó."
- Contraseña: JUEVES
- Pista 1: "Mira la fecha en Propiedades." · Pista 2: "Da clic en la fecha y hora de la barra de tareas para ver el calendario y navega hasta esa fecha."
- ¿Sabías que?: "El calendario de la barra de tareas se abre con un clic en el reloj y puedes moverte por meses y años."

### Final

**16. El caso completo** · Letra L
- Crea:
  - `CASO\evidencia_final.dat`: BMP con el texto "Busca en la carpeta oculta Boveda el archivo más pesado".
  - Carpeta oculta `CASO\Boveda` con 10 archivos .txt de tamaños distintos (entre 1 KB y 40 KB, relleno de texto). El más pesado contiene `01100100`. Los demás contienen números binarios falsos.
- Instrucción: "Último caso: evidencia_final.dat tiene la primera pista. Usa todo lo que aprendiste."
- Contraseña: 100
- Pista 1: "Empieza como en el puzzle 6, después piensa en los puzzles 3 y 9." · Pista 2: "Renombra a .bmp, muestra ocultos, ordena Boveda por Tamaño y convierte el binario con la Calculadora."
- ¿Sabías que?: "Los investigadores digitales usan exactamente estas herramientas: extensiones, archivos ocultos, propiedades y fechas."

**17. Meta**
- Muestra las 16 letras ganadas revueltas (orden aleatorio, guardado en el progreso para que no cambie al reabrir).
- Instrucción: "Con tus 16 letras se forma la frase final. Son dos palabras."
- Contraseña: DETECTIVE DIGITAL (normalizada: DETECTIVEDIGITAL)
- Pista 1: "La primera palabra es lo que has sido todo este tiempo." · Pista 2: "La segunda tiene que ver con las computadoras."
- No da letra. Al acertar pasa a resultados.

### Bonus (después de resultados, en cualquier orden, desde una lista)

**B1. Espejo**
- Crea `CASO\pagina.html`: página simple que en el navegador dice "Aquí no hay nada". Dentro, un comentario `<!-- Contraseña: ESPEJO -->`.
- Contraseña: ESPEJO
- Pista 1: "Lo que ves en el navegador no es todo lo que hay." · Pista 2: "Clic derecho > Abrir con > Bloc de notas (o Ctrl+U en el navegador)."

**B2. Mitades**
- Crea `CASO\mitad_A.bmp` (texto `GIRA`) y `CASO\mitad_B.bmp` (texto `SOL`).
- Contraseña: GIRASOL
- Pista 1: "Cada imagen tiene una parte." · Pista 2: "Abre las dos y acomódalas lado a lado con Windows + Flecha izquierda/derecha."

**B3. Suma de bytes**
- Crea `CASO\Pesos\a.txt`, `b.txt`, `c.txt` con tamaños exactos aleatorios entre 1000 y 5000 bytes (guardados en el progreso).
- Instrucción: "Suma el tamaño exacto en bytes de los 3 archivos de Pesos."
- Contraseña: la suma.
- Pista 1: "En Propiedades aparece el tamaño exacto entre paréntesis." · Pista 2: "Usa la Calculadora para sumar."

**B4. Cerebro de la PC**
- No crea archivos.
- Instrucción: "¿Cuántos procesadores lógicos tiene esta computadora?"
- Contraseña: GetActiveProcessorCount(ALL_PROCESSOR_GROUPS).
- Pista 1: "Administrador de tareas > Rendimiento > CPU." · Pista 2: "Busca «Procesadores lógicos» abajo a la derecha."

## 7. Progreso y resultados

- Progreso en `%LOCALAPPDATA%\DetectiveDigital\progreso_<nombre>.ini` (texto key=value): nombre, ruta del caso, puzzle actual, por puzzle: tiempo activo (segundos), pistas usadas (0-2), intentos fallidos, resuelto (0/1); letras revueltas del meta; datos aleatorios necesarios (sufijos, tamaños de B3, hex de la carpeta).
- Guardar al resolver, al usar pista y cada 30 s.
- Incluir una suma de verificación simple (ej. CRC32 del contenido + sal fija) para detectar ediciones a mano; si no coincide, avisar y ofrecer empezar de nuevo.
- `resultado_<nombre>.txt` en el Escritorio (FOLDERID_Desktop): nombre, fecha, tiempo total, tabla por puzzle (número, título, tiempo mm:ss, pistas, intentos fallidos), bonus resueltos.

## 8. Limpieza

- Manifiesto en `%LOCALAPPDATA%\DetectiveDigital\manifest_<nombre>.txt` con cada archivo y carpeta creada.
- Se limpia SOLO con "Terminar y limpiar", con "Empezar de nuevo" o desde modo maestro. Cerrar la app normalmente NO limpia (para poder continuar otro día).
- Al limpiar: quitar atributo oculto, borrar archivos y luego carpetas (de lo más profundo a lo más alto). Nunca borrar nada que no esté en el manifiesto. Si `rescate.txt` sigue en la Papelera, ignorarlo sin error.
- Al crear: si un nombre ya existe y no está en el manifiesto, no sobrescribir; elegir otro nombre.
- El resultado del Escritorio y el progreso no se borran al limpiar (el progreso sí se borra con "Empezar de nuevo").

## 9. Modo maestro

- Ctrl+Shift+M abre un diálogo que pide PIN (definido en contenido.h, default `CCLE2026`).
- Muestra: nombre, puzzle actual, tabla de tiempos/pistas/intentos.
- Botones: "Saltar puzzle actual" (se marca como saltado en el resultado), "Ver contraseña del puzzle actual", "Reiniciar alumno" (limpia y borra progreso), "Cerrar".

## 10. Interfaz (RainBW)

El diseño visual completo (colores, fuentes, tamaños, componentes, tema claro/oscuro, regla de minúsculas) está en `CLAUDE.md`, sección "Diseño: RainBW traducido a GDI", y se reutiliza de Busca la Llave. Aquí solo lo específico de esta app:

- Ventana fija 900x640 lógicos, centrada, DPI Per-Monitor V2.
- Todos los textos de esta especificación se muestran en minúsculas en la app (ej. "Correcto" → "correcto", "¿Sabías que...?" → "¿sabías que...?"). El contenido de los archivos generados se queda tal cual.
- En instrucciones y pistas, los nombres de archivo, carpetas y atajos van como chip `*resaltado*`.
- Pantalla de puzzle, de arriba a abajo: header invertido (kicker con acto y número, título DETECTIVE DIGITAL, subtítulo con el nombre del puzzle, cronómetro a la derecha) → barra de progreso de 16 → instrucción → campo + "comprobar" → fila de botones (abrir carpeta del caso, pista 1, pista 2) → libreta de letras.
- Las imágenes BMP que genera la app (puzzles 6, 11, 12, 16, B2) NO siguen RainBW: son "evidencia" y usan fondo blanco y texto negro (o los colores que pida cada puzzle).

## 11. Casos borde (igual que Busca la Llave)

- Si Defender tiene acceso controlado a carpetas y bloquea Documentos, crear la carpeta del caso donde sí se pueda escribir y mostrar la ruta real en las instrucciones.
- Si la Papelera no está disponible, el puzzle 14 se cambia por un archivo oculto dentro de una subcarpeta con la misma contraseña, y la instrucción cambia en consecuencia.
- Las instrucciones usan los nombres que muestra el Explorador en español ("Documentos", "Escritorio").

## 12. Fuera de alcance

- Nada de red, servidores ni sincronización entre PCs.
- Nada de calificación numérica.
- Nada de mascota/asistente.
- No instalar nada en la PC ni tocar el registro (salvo lo que Windows haga solo).

## 13. Decisiones tomadas

(Claude Code: anota aquí cualquier decisión que tomes que no estaba especificada.)

**Acordadas con el maestro**
1. En contraseñas solo numéricas (9, 16, B3, B4 y el año del 7) también se ignoran `,` y `.`: "1,998" o "10.983" valen.
2. Saltar un puzzle (modo maestro, o F9 en el build DEV) da la letra y queda como "saltado" en la tabla y en el resultado.

**Nombres, carpetas y archivos**
3. Nombre para archivos: se recorta, se quitan acentos (ñ→n), quedan solo letras y números, los espacios pasan a `_` y el máximo es 30. Se usa en `Caso_<nombre>_<hex>`, `progreso_<nombre>.ini`, `manifest_<nombre>.txt` y `resultado_<nombre>.txt`. Con menos de 2 caracteres se pide otro nombre.
4. Si Defender (acceso controlado) bloquea Documentos, la carpeta del caso se crea en Descargas y, si tampoco se puede, en la carpeta del usuario. Una carpeta cuenta como escribible si se pudo crear y escribir un archivo de prueba dentro.
5. El resultado va al Escritorio; si no se puede, a Descargas. Solo se sobrescribe un `resultado_<nombre>.txt` que haya hecho la app (primera línea `Detective Digital · resultado`). Si el nombre lo ocupa otro archivo, se usa `_2` … `_9`.
6. Si un archivo del caso ya existe y no es de la app, se usa `nombre_2.ext` … `_9`, y la instrucción muestra el nombre real.
7. Las rutas se muestran con el nombre que da el Explorador (en una PC en inglés dice "Desktop" o "Documents").
8. Contenido de los archivos no definido: `pagina.html` (B1) es una página mínima con `<p>Aquí no hay nada.</p>`; los `registro_NN.txt` del 16 y `a/b/c.txt` de B3 tienen una línea y luego relleno de texto hasta el tamaño exacto (con el BOM incluido). El mayor de la Boveda mide entre 36 y 40 KB; los otros 9, entre 1 y 32 KB, separados al menos 1 KB.
9. Puzzle 8: los 8 archivos se llaman `<letra>-<3 hex>.txt` y se fechan a partir de hace 30 días, entre las 8:00 y las 20:00 hora local. Ordenados por nombre no forman la palabra.

**Limpieza**
10. Archivos renombrados (6, 11, 16): si ya no están en su ruta, se borra el archivo de la misma carpeta que tenga el md5 anotado. Nunca se recorren otras carpetas.
11. Lo que se mandó a la Papelera (puzzle 14) se queda en el manifiesto después de limpiar: puede seguir en la Papelera y no cuenta como pendiente.
12. "terminar y limpiar" deja `limpio=1`. Si el alumno vuelve a entrar, "continuar" abre resultados y los bonus vuelven a crear sus archivos. Si queda algo (archivos del alumno dentro del caso), se avisa "quedó 1 elemento…" o "quedaron N elementos…".
13. Cerrar la app no limpia; solo guarda.

**Puzzles**
14. Instrucciones que faltaban: 9 ("…ese número escrito en decimal"), 10 ("quita el ruido…"), B1 y B2.
15. Puzzle 11: un botón "revisar" en lugar del campo de contraseña. Revisa `Viaje_01.bmp` … `Viaje_05.bmp` por md5 y avisa del primer problema: extensión doble, foto equivocada, falta una o sobran fotos. Cada aviso cuenta como intento fallido.
16. Puzzle 13: el proceso se lanza al abrir la app, está en un Job Object (muere con la app) y además vigila al proceso padre (variable `DD_PADRE`), así que su línea de comandos queda limpia: `"<exe>" --clave <palabra>`. Se lanza al entrar a la partida (la palabra es de cada partida; si cambia de alumno, se cierra y se lanza otro). Con el 13 en pantalla, si lo cierran se relanza en ≤ 5 s.
17. Puzzle 14 sin Papelera (red, disco no fijo o Papelera desactivada): se crea `Respaldo\rescate.txt` oculto y cambian la instrucción y las pistas. Al continuar, si `rescate.txt` no está, se da por hecho que sigue en la Papelera y no se regenera; si el alumno vació la Papelera, el maestro salta el puzzle. Para probarlo existe `-DPRUEBA_SIN_PAPELERA` (solo pruebas).
18. Frase final: las 16 letras revueltas (nunca en el orden de la frase) se guardan y no cambian al reabrir. Se muestran en fichas y la pantalla baja 26 px para que quepan. No tiene botón "abrir carpeta del caso".
19. Los bonus no tienen letra ni "¿sabías que?"; al acertar dicen "bonus resuelto". Dentro de un bonus sin resolver hay un botón "volver a la lista" (el tiempo se conserva) para no quedar atrapado.

**Tiempo y pistas**
20. El tiempo activo cuenta mientras el reto está en pantalla aunque la ventana esté minimizada o detrás del Explorador. Cada tic suma como máximo 5 s (una suspensión no infla el tiempo).
21. Pista 1 y pista 2 se habilitan por separado a los 5 y 10 minutos. "pistas" = cuántas abrió.

**Pantallas y modo maestro**
22. Pantallas nuevas: "partida guardada" dentro del inicio (continuar / empezar de nuevo), lista de bonus y resultados (tabla en dos columnas, celdas de bonus, ruta del resultado, "terminar y limpiar" → "salir").
23. Modo maestro: el PIN se pide en un diálogo; la tabla es un ListView con los colores del tema (su encabezado queda con el estilo del sistema). "saltar" cierra el diálogo y muestra el bloque de acierto con la letra ("saltado"). "ver contraseña" en el 11 muestra qué nombre feo corresponde a cada `Viaje_0n.bmp`. "reiniciar alumno" pide confirmación, limpia, borra el avance y vuelve al inicio.
24. El progreso lleva una suma CRC32 con sal. Si alguien lo edita a mano, se avisa y se ofrece empezar de nuevo.

**Contraseñas al azar (versión 2)**
25. Frase final al azar de una lista de 14 frases de exactamente 16 letras (`k_frases`), ninguna con "detective" ni "digital" (es el título de la app y estaba a la vista). Cada puzzle da una letra de la frase en orden revuelto, así que la libreta no la va deletreando. La instrucción de la meta dice cuántas palabras son; la pista 1 da la inicial de la primera palabra y la pista 2, la primera palabra.
26. Contraseñas de palabra (1, 2, 3, 4, 6, 10, 12, 13, 14, B1 y B2) al azar de `k_palabras` (46 palabras), todas distintas en la partida y sin relación con los títulos de los puzzles (ya no hay ESPEJO en "espejo", FANTASMA en "fantasma", etc.), sin X (el ruido del 10) y sin acentos ni Ñ. El 8 usa una de 8 letras de `k_palabras8`. B2 usa una de 6 letras o más y la parte a la mitad.
27. Respuestas numéricas al azar: año de la carta del 7 (1985-2005), número binario del 9 y del 16 (33-254, distintos) y año del diario del 15 (2012-2024; siempre 14 de marzo, día de pi, y la respuesta es el día de la semana que calcula Windows).
28. Imágenes ocultas sin suavizado y con exactamente 2 colores que difieren en 1: el 12 con texto #FEFEFE sobre #FFFFFF, y las mitades de B2 con #010101 sobre #000000. A simple vista no se ven en ningún monitor; con la cubeta de Paint aparecen. Las pistas de B2 lo explican.
29. Todo lo de 25 a 27 se guarda en el progreso (`version=2`: `frase`, `letras`, `meta`, `claves`, `nums`). Una partida guardada con la versión 1 sigue con sus contraseñas fijas de entonces (las de las secciones de puzzles) y al guardarse pasa a versión 2.

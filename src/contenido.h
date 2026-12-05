/* contenido.h - TODOS los textos de la app (ya en minúsculas), contraseñas, pistas y "¿sabías que?".
   En instrucciones y pistas, *asteriscos* = chip resaltado; {0} y {1} = nombres reales del puzzle. */
#ifndef CONTENIDO_H
#define CONTENIDO_H

/* ---------- Modo maestro y datos fijos ---------- */
#define PIN_MAESTRO      L"CCLE2026"
#define CLAVE_PROCESO    L"FARO"          /* solo partidas guardadas con la versión 1 */
#define SAL_PROGRESO     L"RainBW-DetectiveDigital-CCLE"
#define MARCA_RESULTADO  L"Detective Digital · resultado"

/* Colores de las imágenes de evidencia (no son UI: DESIGN.md §10).
   Las ocultas difieren en 1 de su fondo: a simple vista no se ven, con la cubeta de Paint sí. */
#define EVID_BLANCO      RGB(255, 255, 255)
#define EVID_NEGRO       RGB(0, 0, 0)
#define EVID_FANTASMA    RGB(254, 254, 254)   /* puzzle 12, sobre blanco */
#define EVID_SOMBRA      RGB(1, 1, 1)         /* bonus 2, sobre negro */

/* ---------- Inicio ---------- */
#define T_KICKER_INICIO   L"clase de computación · windows 10"
#define T_SUB_INICIO      L"16 casos para resolver con las herramientas de windows"
#define T_ESCRIBE_NOMBRE  L"escribe tu nombre"
#define T_AYUDA_NOMBRE    L"tu nombre y apellido"
#define T_EMPEZAR         L"empezar"
#define T_COMO_SE_JUEGA   L"cómo se juega"
#define T_PASO1_T         L"1. investiga"
#define T_PASO1           L"lee cada caso y usa el explorador y las apps de windows."
#define T_PASO2_T         L"2. escribe la contraseña"
#define T_PASO2           L"cuando la encuentres, escríbela y presiona comprobar."
#define T_PASO3_T         L"3. junta letras"
#define T_PASO3           L"cada caso te da una letra; al final forman una frase."
#define T_NOTA_PISTAS     L"si te atoras, las pistas se activan a los 5 y a los 10 minutos."
#define T_NOTA_GUARDA     L"tu avance se guarda solo: puedes cerrar y seguir otro día."
#define T_FALTA_NOMBRE_T  L"falta tu nombre"
#define T_FALTA_NOMBRE    L"escribe tu nombre (al menos 2 letras) para empezar."

/* Partida guardada */
#define T_PARTIDA_FMT     L"ya tienes una partida guardada: %ls \x00B7 %ls"
#define T_PARTIDA_PUZ_FMT L"puzzle %d de 16"
#define T_PARTIDA_META    L"frase final"
#define T_PARTIDA_RES     L"resultados"
#define T_PARTIDA_BONUS   L"bonus"
#define T_CONTINUAR       L"continuar"
#define T_NUEVO           L"empezar de nuevo"
#define T_CONFIRMA_NUEVO  L"se borrarán los archivos del caso y tu avance. ¿empezar de nuevo?"
#define T_CORRUPTO        L"tu avance guardado se cambió a mano y no lo puedo usar. ¿quieres empezar de nuevo?"
#define T_SIN_CARPETA     L"no pude crear la carpeta del caso en documentos, descargas ni en tu carpeta de usuario. avísale a tu maestro."
#define T_SIN_GUARDAR     L"no pude guardar tu avance. avísale a tu maestro."

/* ---------- Pantalla de puzzle ---------- */
#define T_TIEMPO          L"tiempo"
#define T_CASO_FMT        L"carpeta del caso: *%ls*"
#define T_AYUDA_CLAVE     L"escribe la contraseña"
#define T_COMPROBAR       L"comprobar"
#define T_REVISAR         L"revisar"
#define T_ABRIR           L"abrir carpeta del caso"
#define T_PISTA_FMT       L"pista %d"
#define T_PISTA_EN_FMT    L"pista %d en %ls"
#define T_PISTA_ABIERTA   L"pista %d abierta"
#define T_PISTA_ETIQ      L"*pista %d* %ls"
#define T_LIBRETA         L"libreta"
#define T_ESCRIBE_ALGO    L"escribe una contraseña primero."
#define T_SIN_ARCHIVOS    L"no pude crear los archivos de este puzzle. avísale a tu maestro."
#define T_P11_DOBLE       L"*%ls.bmp* tiene la extensión dos veces. revisa la pista 2."
#define T_P11_FALTA       L"falta *%ls*."
#define T_P11_MAL         L"*%ls* no es la foto correcta."
#define T_P11_SOBRAN      L"en *%ls* sobran fotos: deja solo las 5."
#define T_P11_SIN_CARPETA L"no encuentro la carpeta *%ls*."
#define T_NO_ABRE         L"no pude abrir la carpeta. búscala en el explorador: %ls"
#define T_FALLO1          L"todavía no, sigue investigando."
#define T_FALLO2          L"casi, revisa otra vez."
#define T_FALLO3          L"esa no es, pero vas bien."
#define T_FALLO4          L"intenta de otra forma."
#define T_CORRECTO        L"correcto"
#define T_SALTADO         L"saltado"
#define T_GANASTE_FMT     L"ganaste la letra *%lc*"
#define T_SALTADO_FMT     L"el maestro saltó este puzzle. te toca la letra *%lc*"
#define T_SABIAS          L"¿sabías que...?"
#define T_SIGUIENTE       L"siguiente puzzle"
#define T_IR_META         L"ir a la frase final"
#define T_BONUS_RESUELTO  L"bonus resuelto"
#define T_VOLVER_LISTA    L"volver a la lista"
#define T_DEV_CLAVE_FMT   L"dev \x00B7 clave: %ls"
#define T_TITULO_HEADER   L"DETECTIVE DIGITAL"
#define T_KICKER_META     L"final \x00B7 frase final"
#define T_KICKER_FINAL    L"final \x00B7 puzzle %d de %d"
#define T_KICKER_ACTO     L"acto %d \x00B7 puzzle %d de %d"
#define T_KICKER_BONUS    L"bonus \x00B7 b%d de %d"
#define T_BONUS_NUM       L"b%d"
#define T_SIN_DATOS       L"no pude preparar la carpeta de trabajo en %LOCALAPPDATA%."

/* ---------- Resultados ---------- */
#define T_TIEMPO_TOTAL    L"tiempo total"
#define T_COL_PUZZLE      L"puzzle"
#define T_COL_TIEMPO      L"tiempo"
#define T_COL_PISTAS      L"pistas"
#define T_COL_FALLOS      L"fallos"
#define T_SALTADO_SUF     L" (saltado)"
#define T_BONUS_H         L"bonus"
#define T_BONUS_CELDA     L"b%d \x00B7 %ls"
#define T_PENDIENTE       L"pendiente"
#define T_RES_GUARDADO    L"guardé tu resultado en *%ls*"
#define T_RES_NO_GUARDADO L"no pude guardar el resultado en el escritorio ni en descargas. avísale a tu maestro."
#define T_BTN_BONUS       L"bonus"
#define T_TERMINAR        L"terminar y limpiar"
#define T_CONFIRMA_TERMINAR L"se borrarán todos los archivos del caso. tu resultado se queda en el escritorio. ¿terminar?"
#define T_LIMPIO_OK       L"listo: borré todo lo del caso."
#define T_LIMPIO_RESTO1   L"quedó 1 elemento: hay archivos que no son de la app."
#define T_LIMPIO_RESTO    L"quedaron %d elementos: hay archivos que no son de la app."
#define T_SALIR           L"salir"

/* ---------- Modo maestro ---------- */
#define T_M_TITULO        L"modo maestro"
#define T_PIN_ETIQ        L"pin del maestro"
#define T_PIN_ENTRAR      L"entrar"
#define T_PIN_CANCELAR    L"cancelar"
#define T_PIN_MAL         L"pin incorrecto."
#define T_M_INFO_FMT      L"alumno: %ls \x00B7 %ls"
#define T_M_EN_PUZZLE     L"puzzle actual: %d de 16"
#define T_M_EN_META       L"en la frase final"
#define T_M_EN_BONUS_FMT  L"en el bonus b%d"
#define T_M_EN_LISTA      L"en la lista de bonus"
#define T_M_EN_RES        L"en resultados"
#define T_M_SIN_ALUMNO    L"todavía no hay alumno."
#define T_M_SALTAR        L"saltar puzzle actual"
#define T_M_VER           L"ver contraseña"
#define T_M_REINICIAR     L"reiniciar alumno"
#define T_M_CERRAR        L"cerrar"
#define T_M_CLAVE_FMT     L"contraseña de %ls: %ls"
#define T_M_MAPEO_FMT     L"puzzle 11 (renombrar así):\n%ls"
#define T_M_CONFIRMA_FMT  L"se borrarán los archivos del caso y el avance de %ls. ¿reiniciar?"
#define T_COL_ESTADO      L"estado"
#define T_EST_RESUELTO    L"resuelto"

/* ---------- Lista de bonus ---------- */
#define T_BONUS_SUB       L"4 retos extra, en el orden que quieras"
#define T_BONUS_BTN       L"b%d \x00B7 %ls"
#define T_BONUS_HECHO     L"resuelto en %ls"
#define T_BONUS_HECHO1    L"resuelto en %ls \x00B7 1 pista"
#define T_BONUS_HECHO2    L"resuelto en %ls \x00B7 2 pistas"
#define T_BONUS_SALTADO   L"saltado"
#define T_VOLVER_RES      L"volver a resultados"

/* Archivo resultado_<nombre>.txt (contenido de archivo: mayúsculas normales) */
#define RES_NOMBRE        L"Nombre: %ls\n"
#define RES_INICIO        L"Inicio: %02u/%02u/%04u %02u:%02u\n"
#define RES_FIN           L"Fin: %02u/%02u/%04u %02u:%02u\n"
#define RES_SIN_FIN       L"Fin: (sin terminar)\n"
#define RES_TOTAL         L"Tiempo total: %ls\n\n"
#define RES_CABECERA      L" #   Puzzle                    Tiempo   Pistas  Fallos  Estado\n"
#define RES_FILA          L" %-3ls %-25.25ls %-8ls %-7ls %-7ls %ls\n"
#define RES_BONUS         L"\nBonus resueltos: %d de %d\n"
#define RES_RESUELTO      L"resuelto"
#define RES_SALTADO       L"saltado"
#define RES_PENDIENTE     L"pendiente"
#define RES_VACIO         L"--"
#define RES_BONUS_NUM     L"B%d"

/* ---------- Tabla de puzzles (solo puzzles.c define CONTENIDO_TABLAS) ---------- */
#ifdef CONTENIDO_TABLAS

typedef struct {
    const WCHAR *titulo;       /* subtítulo del header y nombre en tablas */
    const WCHAR *instr;        /* con *chips*; {0} y {1} = nombres reales */
    const WCHAR *pista[2];
    const WCHAR *sabias;       /* NULL en la meta y en los bonus */
    WCHAR        letraV1;      /* letra y contraseña de las partidas guardadas con la versión 1; */
    const WCHAR *claveV1;      /* las partidas nuevas las eligen al azar (Juego_NuevosDatos) */
} TextoPuzzle;

static const TextoPuzzle k_puz[NUM_RETOS + 1] = {
    { L"", L"", { L"", L"" }, NULL, 0, NULL },

    /* ----- Acto 1: Explorador y Bloc de notas ----- */
    { L"hasta el fondo",
      L"abre *{0}*. la contraseña está escondida en algún lugar del archivo.",
      { L"no todo está al principio.",
        L"*ctrl+fin* te lleva directo al final del archivo." },
      L"ctrl+inicio y ctrl+fin funcionan en casi cualquier programa: word, el navegador, excel. "
      L"te ahorran mucho scroll.",
      L'D', L"ABISMO" },

    { L"horizonte",
      L"abre *{0}*. parece que no dice nada... ¿o sí?",
      { L"hay algo más allá de lo que alcanzas a ver.",
        L"en el bloc de notas: *formato* \x203A *ajuste de línea*." },
      L"el ajuste de línea hace que el texto largo se acomode al ancho de la ventana en vez de seguir "
      L"de largo hacia la derecha.",
      L'E', L"HORIZONTE" },

    { L"sombras",
      L"en la carpeta del caso hay una carpeta que no quiere que la veas.",
      { L"algunas carpetas no se ven a simple vista.",
        L"en el explorador: *vista* \x203A activa *elementos ocultos*." },
      L"windows esconde muchas carpetas del sistema para que nadie las borre por accidente. "
      L"por eso están ocultas por defecto.",
      L'T', L"SOMBRA" },

    { L"aguja en el pajar",
      L"en *{0}* está la contraseña justo después de la palabra *clave:* (no hace falta leerlo todo).",
      { L"no lo leas, búscalo.",
        L"presiona *ctrl+b* (o *ctrl+f*) y escribe *clave:*" },
      L"ctrl+f (o ctrl+b en algunos programas en español) busca texto en casi cualquier programa, "
      L"incluso en páginas web.",
      L'E', L"BRUJULA" },

    { L"conoce tu pc",
      L"la contraseña es el nombre de esta computadora.",
      { L"búscalo en *configuración* \x203A *sistema*.",
        L"al final del menú: *acerca de* \x203A *nombre del dispositivo*." },
      L"cada computadora en una red tiene un nombre. así se distinguen entre ellas, por ejemplo al "
      L"compartir archivos o impresoras.",
      L'C', NULL },

    /* ----- Acto 2: Propiedades y renombrar ----- */
    { L"evidencia corrupta",
      L"*{0}* no se puede abrir. alguien le cambió algo al nombre.",
      { L"windows no sabe con qué programa abrirlo.",
        L"activa *vista* \x203A *extensiones de nombre de archivo* y cámbiala a *.bmp*." },
      L"la extensión (.txt, .bmp, .mp3) le dice a windows con qué programa abrir un archivo. si la "
      L"cambias mal, el archivo no se daña, pero windows ya no sabe qué hacer con él.",
      L'T', L"TORMENTA" },

    { L"viaje en el tiempo",
      L"*{0}* es más vieja de lo que parece. la contraseña es el año en que se modificó.",
      { L"los archivos guardan cuándo fueron creados y modificados.",
        L"*clic derecho* \x203A *propiedades*." },
      L"cuando copias un archivo, windows le pone fecha de creación nueva, pero conserva la de "
      L"modificación.",
      L'I', L"1998" },

    { L"en orden",
      L"en la carpeta *{0}*, la primera letra de cada archivo forma una palabra si los acomodas en el "
      L"orden en que fueron modificados.",
      { L"usa la vista *detalles*.",
        L"ordena por *fecha de modificación*, del más viejo al más nuevo." },
      L"puedes ordenar los archivos por nombre, fecha, tipo o tamaño dando clic en el encabezado de "
      L"cada columna. un segundo clic invierte el orden.",
      L'V', L"MARIPOSA" },

    { L"ceros y unos",
      L"en *{0}* hay un mensaje interceptado. la contraseña es ese número escrito en decimal.",
      { L"es un número en binario, el idioma de las computadoras.",
        L"*calculadora* \x203A menú \x203A *programador* \x203A selecciona *bin* y escribe el número." },
      L"las computadoras guardan todo con ceros y unos (bits). 8 bits forman un byte.",
      L'E', L"90" },

    { L"ruido",
      L"*{0}* llegó con interferencia. quita el ruido y aparecerá la contraseña.",
      { L"sobra una letra que se repite mucho.",
        L"en el bloc de notas: *ctrl+h*, reemplaza *x* por nada." },
      L"reemplazar (ctrl+h) cambia todas las coincidencias de una vez. en word funciona igual y ahorra "
      L"muchísimo tiempo.",
      L'D', L"MURCIELAGO" },

    { L"ordena el archivo",
      L"renombra las 5 fotos de *{0}* como *Viaje_01.bmp*, *Viaje_02.bmp*... según el número que tiene "
      L"cada una. cuando termines presiona *revisar*.",
      { L"*f2* sirve para renombrar rápido.",
        L"no borres el *.bmp* del final; si las extensiones están ocultas, no lo escribas." },
      L"si seleccionas varios archivos y presionas f2, windows les pone el mismo nombre con números: "
      L"viaje (1), viaje (2)...",
      L'I', NULL },

    /* ----- Acto 3: Apps de Windows ----- */
    { L"fantasma",
      L"*{0}* parece una hoja vacía, pero esconde algo.",
      { L"ábrela con *paint*.",
        L"usa la *cubeta de relleno* con un color oscuro sobre el fondo." },
      L"la cubeta solo rellena los píxeles que son exactamente del mismo color. por eso aparecen las "
      L"letras, aunque a simple vista no se distingan.",
      L'G', L"FANTASMA" },

    { L"proceso secreto",
      L"la app dejó un proceso trabajando en segundo plano. su contraseña está en cómo fue iniciado.",
      { L"*ctrl+shift+esc* abre el administrador de tareas. ve a la pestaña *detalles*.",
        L"*clic derecho* en los encabezados \x203A *seleccionar columnas* \x203A activa *línea de comandos*." },
      L"muchos programas, como chrome, abren varias copias de sí mismos en segundo plano. por eso a "
      L"veces ves el mismo programa muchas veces en el administrador de tareas.",
      L'I', CLAVE_PROCESO },

    { L"rescate",
      L"alguien borró *{0}* de la carpeta del caso. recupéralo.",
      { L"lo borrado no siempre desaparece de inmediato.",
        L"abre la *papelera de reciclaje*, *clic derecho* en el archivo \x203A *restaurar*." },
      L"lo que borras va a la papelera y se puede recuperar. shift+supr lo borra directo, sin pasar "
      L"por la papelera.",
      L'T', L"RESCATE" },

    { L"¿qué día fue?",
      L"*{0}* se escribió un día especial. la contraseña es el día de la semana en que se modificó.",
      { L"mira la fecha en *propiedades*.",
        L"da clic en la fecha y hora de la barra de tareas para ver el calendario y navega hasta esa fecha." },
      L"el calendario de la barra de tareas se abre con un clic en el reloj y puedes moverte por meses "
      L"y años.",
      L'A', L"JUEVES" },

    /* ----- Final ----- */
    { L"el caso completo",
      L"último caso: *{0}* tiene la primera pista. usa todo lo que aprendiste.",
      { L"empieza como en el puzzle 6, después piensa en los puzzles 3 y 9.",
        L"renombra a *.bmp*, muestra ocultos, ordena *{1}* por *tamaño* y convierte el binario con la "
        L"*calculadora*." },
      L"los investigadores digitales usan exactamente estas herramientas: extensiones, archivos "
      L"ocultos, propiedades y fechas.",
      L'L', L"100" },

    { L"meta",
      L"con las 16 letras de tu libreta se forma la frase final. son {0} palabras.",
      { L"la primera palabra empieza con *{0}*.",
        L"la primera palabra es *{0}*." },
      NULL, 0, L"DETECTIVE DIGITAL" },

    /* ----- Bonus ----- */
    { L"espejo",
      L"abre *{0}*. en el navegador dice que no hay nada... ¿será cierto?",
      { L"lo que ves en el navegador no es todo lo que hay.",
        L"*clic derecho* \x203A *abrir con* \x203A *bloc de notas* (o *ctrl+u* en el navegador)." },
      NULL, 0, L"ESPEJO" },

    { L"mitades",
      L"la contraseña quedó partida en dos imágenes que parecen vacías: *{0}* y *{1}*.",
      { L"cada imagen tiene una mitad, escondida como en el puzzle 12.",
        L"en *paint* rellena el fondo de cada una con un color claro usando la *cubeta*, y junta las dos mitades." },
      NULL, 0, L"GIRASOL" },

    { L"suma de bytes",
      L"suma el tamaño exacto en bytes de los 3 archivos de *{0}*.",
      { L"en *propiedades* aparece el tamaño exacto entre paréntesis.",
        L"usa la *calculadora* para sumar." },
      NULL, 0, NULL },

    { L"cerebro de la pc",
      L"¿cuántos procesadores lógicos tiene esta computadora?",
      { L"*administrador de tareas* \x203A *rendimiento* \x203A *cpu*.",
        L"busca *procesadores lógicos* abajo a la derecha." },
      NULL, 0, NULL },
};

/* ---------- Contenido de los archivos (texto de archivo: mayúsculas normales) ---------- */

/* Puzzle 1: bitacora.txt = título + 1998 líneas armadas al azar + la contraseña al final */
static const WCHAR *k_bitSujeto[] = {
    L"El guardia", L"La detective", L"El cartero", L"Un vecino", L"La conserje", L"El técnico",
    L"La cámara 4", L"El perro del vecino", L"La jefa de turno", L"Un repartidor", L"El velador", L"La asistente"
};
static const WCHAR *k_bitAccion[] = {
    L"revisó", L"recorrió", L"cerró", L"abrió", L"vigiló", L"fotografió", L"barrió", L"inspeccionó",
    L"anotó lo que vio en", L"cruzó", L"iluminó", L"limpió", L"buscó huellas en", L"midió", L"dejó una nota en"
};
static const WCHAR *k_bitLugar[] = {
    L"la bodega", L"el pasillo norte", L"la azotea", L"el estacionamiento", L"la recepción", L"el archivo",
    L"la cocina", L"el elevador", L"la sala de juntas", L"el jardín", L"la escalera de servicio", L"el cuarto de máquinas"
};
static const WCHAR *k_bitFinal[] = {
    L"sin novedad", L"y todo estaba en orden", L"y encontró polvo", L"pero no vio a nadie",
    L"y escuchó un ruido lejano", L"y apagó la luz", L"y siguió su ronda", L"y se tomó un café"
};
#define BIT_TITULO   L"Bitácora de vigilancia - Edificio Central\n"
#define BIT_LINEA    L"[día %02d, %02d:%02d] %ls %ls %ls %ls.\n"
#define BIT_CLAVE    L"Contraseña: %ls\n"

/* Puzzle 2 */
#define NOTA_LARGA_1 L"Esta nota parece vacía...\n"
#define NOTA_LARGA_2 L"%ls\n"

/* Puzzle 3 */
#define PRIVADO_CLAVE L"Contraseña: %ls\n"

/* Puzzle 4: expediente.txt con ~150 líneas; "clave:" aparece una sola vez */
static const WCHAR *k_expSujeto[] = {
    L"El testigo", L"La guardia nocturna", L"El director del museo", L"Una visitante", L"El encargado de limpieza",
    L"La experta en arte", L"El chofer", L"Un turista", L"La recepcionista", L"El jardinero"
};
static const WCHAR *k_expVerbo[] = {
    L"declaró que vio", L"aseguró que escuchó", L"recordó", L"no pudo explicar", L"dibujó", L"describió",
    L"negó haber visto", L"señaló"
};
static const WCHAR *k_expCosa[] = {
    L"una sombra cerca de la vitrina", L"pasos en la sala de esculturas", L"un mapa doblado en cuatro",
    L"una linterna encendida a medianoche", L"una puerta entreabierta", L"a un hombre con sombrero gris",
    L"un reloj detenido a las 3:15", L"huellas de lodo en la escalera", L"una ventana sin seguro",
    L"un sobre sin remitente"
};
#define EXP_TITULO   L"Expediente 0417 - El caso del museo\n"
#define EXP_SECCION  L"\nSección %d\n"
#define EXP_LINEA    L"%ls %ls %ls.\n"
static const WCHAR *k_expSenuelo[] = { L"llave: CANDADO\n", L"clav: PUERTA\n", L"clave secreta: no aquí\n" };
#define EXP_CLAVE    L"clave: %ls\n"
#define EXP_BUSCAR   L"clave:"

/* Puzzle 6 */

/* Puzzle 7 (la carta no menciona el año) */
#define CARTA_TEXTO  L"Querida Lucía:\n\nTe escribo desde la casa de los abuelos. Aquí todavía no llega el internet, " \
                     L"así que mando esta carta en un disquete.\n\nEl verano está muy caluroso y ya terminé de " \
                     L"leer todos los cómics del tío Beto. Mañana vamos al río.\n\nTu primo,\nMateo\n"

/* Puzzle 8: un recuerdo por archivo (la primera letra de cada nombre sale de la contraseña) */
static const WCHAR *k_p8texto[8] = {
    L"Hoy encontré una caja vieja en el desván.\n",
    L"Adentro había fotos de un viaje a la playa.\n",
    L"En una foto salimos todos sonriendo junto al mar.\n",
    L"Mi mamá dice que ese día llovió en la tarde.\n",
    L"Guardé las fotos en un álbum nuevo.\n",
    L"Le pregunté a mi abuela quién tomó la foto.\n",
    L"Dijo que fue el vecino, con su cámara de rollo.\n",
    L"Al final pegué esa foto en la portada del álbum.\n"
};

/* Puzzle 9 y 10 */
#define CODIGO_TEXTO  L"Mensaje interceptado: %ls\nEstá en binario.\n"
#define RUIDO_TEXTO   L"Transmisión con interferencia:\n%ls\n"
#define RUIDO_LETRA   L'X'                    /* las contraseñas del pool no tienen X */

/* Puzzle 11: nombres feos de las 5 fotos */
static const WCHAR *k_p11nombre[5] = {
    L"IMG_20230714_093512.bmp", L"foto final (2).bmp", L"copia de copia.bmp", L"asdfgh.bmp", L"nueva.bmp"
};
#define P11_DESTINO  L"Viaje_%02d.bmp"

/* Puzzle 12, 14 y 15 */
#define RESCATE_TEXTO L"Contraseña: %ls\n"
#define DIARIO_TEXTO  L"Querido diario:\n\nHoy fue un día especial. En la escuela celebramos el día de pi y " \
                      L"llevamos pasteles redondos. Mi amiga Sofía ganó el concurso de memoria: recitó 40 " \
                      L"decimales sin equivocarse.\n\nEn la tarde llovió y nos quedamos jugando dominó.\n"

/* Bonus */
#define B1_HTML       L"<!DOCTYPE html>\n<html lang=\"es\">\n<head>\n<meta charset=\"utf-8\">\n<title>Página</title>\n" \
                      L"</head>\n<body>\n<!-- Contraseña: %ls -->\n<p>Aquí no hay nada.</p>\n</body>\n</html>\n"
#define B3_LINEA      L"Archivo de pesos.\n"
#define B3_RELLENO    "Este archivo solo ocupa espacio. "

/* Puzzle 16 */
#define P16_LINEA1    L"Busca en la carpeta oculta Boveda"
#define P16_LINEA2    L"el archivo más pesado"
#define P16_CODIGO    L"Código: %ls\n"
#define P16_RELLENO   "Registro de acceso a la boveda sin novedad. "

/* ---------- Pools: cada partida elige al azar (DESIGN.md §13) ----------
   Frase final: exactamente 16 letras, sin "detective" ni "digital" (el título de la app). */
static const WCHAR *k_frases[] = {
    L"PISTAS ESCONDIDAS", L"INVESTIGADOR NATO", L"VERDADERO EXPERTO", L"CODIGO DESCIFRADO",
    L"MISTERIO RESUELTO", L"GRAN INVESTIGADOR", L"CEREBRO BRILLANTE", L"LUPA Y COMPUTADORA",
    L"ENIGMAS RESUELTOS", L"INTELIGENCIA PURA", L"TRABAJO IMPECABLE", L"PROBLEMA RESUELTO",
    L"PENSAMIENTO AGUDO", L"AMO DEL EXPLORADOR",
};
static const WCHAR *k_numPalabras[] = { L"", L"una", L"dos", L"tres", L"cuatro" };

/* Contraseñas de palabra: sin relación con los títulos, sin X (ruido), sin acentos ni Ñ.
   El puzzle 8 usa una de 8 letras (una por archivo de Recuerdos). */
static const WCHAR *k_palabras8[] = {
    L"MARIPOSA", L"CANGREJO", L"ELEFANTE", L"PINGUINO", L"CARACOLA", L"GUITARRA", L"TROMPETA",
    L"PARAGUAS", L"CAMALEON", L"LIMONADA", L"PALOMITA", L"CALABAZA", L"PIRAMIDE", L"CUADERNO",
    L"ESTRELLA",
};
static const WCHAR *k_palabras[] = {
    L"AGUACATE", L"BALLENA", L"BRUJULA", L"CACTUS", L"CANELA", L"CASTILLO", L"CEREZA", L"COMETA",
    L"CORONA", L"DRAGON", L"GALLETA", L"GIRASOL", L"HAMACA", L"JIRAFA", L"LAGARTO", L"LECHUZA",
    L"MAPACHE", L"PALETA", L"PANTERA", L"PELICANO", L"PIMIENTA", L"PIZARRA", L"PLATANO", L"RELAMPAGO",
    L"SANDIA", L"SIRENA", L"TAMBOR", L"TOMATE", L"TUCAN", L"VAINILLA", L"VOLCAN", L"ZAFIRO",
    L"MURCIELAGO", L"TORMENTA", L"TORTUGA", L"MANZANA", L"ARDILLA", L"CHOCOLATE", L"BICICLETA",
    L"COCODRILO", L"ZANAHORIA", L"PALMERA", L"CANGURO", L"TIBURON", L"MAGNOLIA", L"TULIPAN",
};

/* Puzzle 15: día de la semana (GetDayOfWeek: 0 = domingo) */
static const WCHAR *k_dias[7] = {
    L"DOMINGO", L"LUNES", L"MARTES", L"MIÉRCOLES", L"JUEVES", L"VIERNES", L"SÁBADO",
};

/* Puzzle 14 cuando la Papelera no está disponible */
static const WCHAR k_instr14b[] =
    L"*{0}* se escondió dentro de la carpeta *{1}* del caso. encuéntralo.";
static const WCHAR *k_pistas14b[2] = {
    L"algunos archivos no se ven a simple vista.",
    L"en el explorador: *vista* \x203A activa *elementos ocultos*."
};

#endif /* CONTENIDO_TABLAS */

#endif

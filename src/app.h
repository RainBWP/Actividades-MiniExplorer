/* app.h - Declaraciones compartidas de "Detective Digital" */
#ifndef APP_H
#define APP_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00   /* Windows 10 */
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#define COBJMACROS
#define STRSAFE_NO_DEPRECATE

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <bcrypt.h>
#include <strsafe.h>
#include <wchar.h>
#include <stdlib.h>
#include <stdarg.h>
#include "recursos.h"

/* ---------- Constantes generales ---------- */
#define NUM_PUZZLES     16          /* 1..16 dan letra */
#define PUZ_META        17
#define PUZ_B1          18          /* 18..21 = B1..B4 */
#define NUM_BONUS       4
#define NUM_RETOS       21
#define RUTA            520         /* tamaño de búfer para rutas */
#define NOM_LEN         64          /* nombres reales de archivos y carpetas de un puzzle */
#define APP_CLASE       L"DetectiveDigital.Ventana"
#define APP_TITULO      L"Detective Digital"
#define APP_MUTEX       L"Local\\RainBW.DetectiveDigital"
#define ESTILO_VENTANA  (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN)
#define ID_TIMER        1

/* Segundos de tiempo activo para habilitar cada pista (se pueden bajar al probar) */
#ifndef PISTA1_SEG
#define PISTA1_SEG      300
#endif
#ifndef PISTA2_SEG
#define PISTA2_SEG      600
#endif

/* Paleta RainBW (CLAUDE.md): solo estos 4 colores */
#define RB_NEGRO     RGB(0x00, 0x00, 0x00)
#define RB_AMARILLO  RGB(0xFF, 0xE1, 0x00)
#define RB_BLANCO    RGB(0xFF, 0xFF, 0xFF)
#define RB_GRIS      RGB(0x74, 0x74, 0x74)

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* ---------- Tipos ---------- */
typedef enum { PANT_INICIO, PANT_PUZZLE, PANT_RESULTADOS, PANT_BONUS } Pantalla;
typedef enum { MSG_NINGUNO, MSG_INFO, MSG_CASI } TipoMensaje;
typedef enum { EST_PENDIENTE = 0, EST_RESUELTO = 1, EST_SALTADO = 2 } Estado;

/* Registro de un reto: tiempo activo, pistas abiertas (bits 1 y 2), intentos fallidos y estado */
typedef struct {
    DWORD  seg;
    int    pistas;
    int    fallos;
    Estado estado;
} Registro;

/* Datos aleatorios de la partida: todo se guarda en el progreso */
typedef struct {
    WCHAR     hex[5];                         /* sufijo de la carpeta del caso */
    WCHAR     nom[NUM_RETOS + 1][2][NOM_LEN]; /* nombres reales usados en las instrucciones */
    WCHAR     frase[24];                      /* frase final, con espacios */
    WCHAR     letras[NUM_PUZZLES + 1];        /* letra que da cada puzzle 1..16: la frase revuelta */
    WCHAR     meta[NUM_PUZZLES + 1];          /* las fichas de la meta (revueltas también en partidas v1) */
    WCHAR     clave[NUM_RETOS + 1][16];       /* contraseñas de palabra elegidas al azar */
    int       p7anio, p9num, p15anio, p16num; /* respuestas numéricas de la partida */
    WCHAR     p8suf[8][4];                    /* sufijos hex de Recuerdos (en el orden de la palabra) */
    ULONGLONG p8ft[8];                        /* FILETIME UTC de cada uno */
    int       p11num[5];                      /* número (1..5) que muestra la foto de nombre feo k */
    WCHAR     p11md5[5][33];                  /* md5 de la foto con número n (índice n-1) */
    int       p14modo;                        /* 0 sin crear, 1 papelera, 2 oculto */
    int       p16tam[10];                     /* tamaños de los archivos de Boveda */
    int       p16mayor;                       /* índice del más pesado */
    int       b3tam[3];                       /* tamaños de a.txt, b.txt y c.txt */
} Datos;

/* Estado del juego */
typedef struct {
    HINSTANCE   hInst;
    HWND        hwnd;
    Pantalla    pantalla;
    WCHAR       nombre[32];                   /* como lo escribió el alumno */
    WCHAR       archivo[32];                  /* limpio, para nombres de archivo */
    WCHAR       caso[RUTA];                   /* ruta real de la carpeta del caso */
    WCHAR       casoMostrar[RUTA];            /* "Documentos › Caso_Ana_7f3a" */
    int         actual;                       /* 1..21 */
    Registro    reg[NUM_RETOS + 1];
    Datos       d;
    SYSTEMTIME  inicio, fin;
    BOOL        hayFin, limpio;
    BOOL        resuelto;                     /* el reto en pantalla ya se resolvió */
    BOOL        preparado;                    /* sus archivos están listos */
    TipoMensaje tipoMsg;
    WCHAR       mensaje[400];
    WCHAR       instr[1600];                  /* instrucción ya armada (con *chips*) */
    WCHAR       pistaTxt[2][600];             /* pistas ya armadas */
    WCHAR       clave[128];                   /* contraseña esperada, ya normalizada */
    ULONGLONG   msAcum, ultimoTick;           /* tiempo activo del reto en pantalla */
    BOOL        hayPartida;                   /* panel "partida guardada" en el inicio */
    int         partidaPuzzle;
    DWORD       partidaSeg;
    WCHAR       rutaResultado[RUTA];          /* dónde quedó resultado_<nombre>.txt */
    int         limpiezaPendientes;           /* -1 = todavía no se limpia */
} Juego;

/* Colores semánticos (claro: fondo amarillo y texto negro; oscuro: al revés) */
typedef struct {
    COLORREF texto, fondo, acento, deshab;
    BOOL     oscuro;
} Tema;

/* Controles y recursos gráficos */
typedef struct {
    UINT   dpi;
    float  escala;
    int    ancho, alto;                       /* tamaño del área cliente en píxeles */
    BOOL   sofia;                             /* TRUE si cargaron las Sofia Sans empotradas */
    Tema   t;
    HFONT  fTitulo, fKicker, fSubHeader, fH1, fH2, fH3;
    HFONT  fInstr, fInstrB, fInstr22, fInstr22B;
    HFONT  fTexto, fTextoB, fChico, fChicoB, fBoton, fEdit;
    HFONT  fNotaHeader, fLetraGrande, fLetraMeta, fDlg, fDlgB;
    HWND   hEditNombre, hBtnEmpezar, hBtnContinuar, hBtnNuevo;
    HWND   hEditClave, hBtnComprobar, hBtnRevisar, hBtnAbrir, hBtnPista1, hBtnPista2, hBtnSiguiente;
    HWND   hBtnBonus, hBtnTerminar, hBtnB[NUM_BONUS], hBtnVolver, hBtnSalir;
    HWND   hover;                             /* botón bajo el ratón */
    HBRUSH brFondo;
    HICON  icono, iconoChico;
} Ui;

/* Identificadores de controles */
enum {
    IDC_NOMBRE = 1001, IDC_EMPEZAR, IDC_CONTINUAR, IDC_NUEVO, IDC_CLAVE, IDC_COMPROBAR, IDC_REVISAR,
    IDC_ABRIR, IDC_PISTA1, IDC_PISTA2, IDC_SIGUIENTE, IDC_BONUS, IDC_TERMINAR,
    IDC_B1, IDC_B2, IDC_B3, IDC_B4, IDC_VOLVER, IDC_SALIR
};

extern Juego g;
extern Ui    ui;

#include "util.h"
#include "progreso.h"
#include "puzzles.h"
#include "ui.h"

#endif

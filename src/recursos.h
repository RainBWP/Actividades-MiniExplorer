/* recursos.h - Identificadores compartidos entre recursos.rc y el código C */
#ifndef RECURSOS_H
#define RECURSOS_H

#define IDI_APP            1      /* Ícono de la aplicación (lupa) */

/* Modo maestro: PIN (los textos se ponen desde contenido.h) */
#define IDD_PIN            100
#define IDC_PIN_ETIQ       101
#define IDC_PIN_EDIT       102
#define IDC_PIN_MSG        103

/* Modo maestro: tabla y acciones */
#define IDD_MAESTRO        110
#define IDC_M_INFO         111
#define IDC_M_LISTA        112
#define IDC_M_SALTAR       113
#define IDC_M_VER          114
#define IDC_M_REINICIAR    115
#define IDC_M_CLAVE        116

/* Las fuentes Sofia Sans (si existen) se empotran como tipo "FUENTE" con ids 301+ */
#define ID_FUENTE_BASE     300

#endif

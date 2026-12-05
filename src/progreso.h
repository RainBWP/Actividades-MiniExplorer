/* progreso.h - Progreso del alumno, manifiesto, limpieza, carpeta del caso y resultado */
#ifndef PROGRESO_H
#define PROGRESO_H

typedef enum { PRG_NO_EXISTE, PRG_OK, PRG_CORRUPTO } EstadoProgreso;

BOOL  App_InitCarpetas(void);              /* %LOCALAPPDATA%\DetectiveDigital */
const WCHAR *App_CarpetaDatos(void);
void  Progreso_Rutas(const WCHAR *archivo); /* rutas de progreso_ y manifest_ del alumno */
EstadoProgreso Progreso_Cargar(Juego *j);  /* lee y valida el crc */
BOOL  Progreso_Guardar(const Juego *j);
BOOL  Progreso_Borrar(void);

BOOL  Manifiesto_Agregar(WCHAR tipo, const WCHAR *md5, const WCHAR *ruta);  /* 'A','C','P'; md5 o NULL */
BOOL  Manifiesto_Contiene(const WCHAR *ruta);
BOOL  Manifiesto_Md5(const WCHAR *ruta, WCHAR md5[33]);
int   Limpieza_Ejecutar(void);             /* cuántos elementos quedaron (sin contar la Papelera) */

BOOL  Caso_Crear(Juego *j);                /* Caso_<archivo>_<hex> en Documentos (o respaldo) */
BOOL  Caso_Asegurar(Juego *j);             /* al continuar: si ya no existe, la vuelve a crear */
BOOL  Presente(const WCHAR *ruta);         /* existe, o está renombrado en la misma carpeta (por md5) */
BOOL  Resultado_Guardar(const Juego *j, WCHAR *mostrar, size_t cap); /* mostrar: "Escritorio › resultado_x.txt" */
BOOL  Carpeta_BuscarMd5(const WCHAR *carpeta, const WCHAR *md5, WCHAR *encontrado); /* archivo con ese md5 */

#endif

/* util.h - Utilidades: azar, hashes, cadenas, normalización, rutas, archivos y BMP */
#ifndef UTIL_H
#define UTIL_H

/* ---------- Azar (BCryptGenRandom) ---------- */
void  Azar_Bytes(void *buf, ULONG n);
UINT  Azar(UINT n);                                        /* 0..n-1 */
int   AzarRango(int a, int b);                             /* a..b */
void  Barajar(int *v, int n);

/* ---------- Hashes ---------- */
BOOL  Md5Bytes(const BYTE *datos, ULONG n, BYTE dig[16]);
void  Md5Hex(const BYTE dig[16], WCHAR hex[33]);           /* 32 hex en minúsculas */
BOOL  Md5Archivo(const WCHAR *ruta, WCHAR hex[33]);
DWORD Crc32(const BYTE *datos, size_t n, DWORD crc);       /* crc inicial 0 */

/* ---------- Cadenas ---------- */
void  Cad_Copiar(WCHAR *dst, size_t cap, const WCHAR *src);
void  Cad_Recortar(WCHAR *s);
BOOL  Cad_IgualSinMayus(const WCHAR *a, const WCHAR *b);
void  NormalizarClave(const WCHAR *in, WCHAR *out, size_t cap);   /* DESIGN.md §4 */
BOOL  EsNumero(const WCHAR *s);                                   /* solo dígitos (y no vacío) */
BOOL  NombreParaArchivo(const WCHAR *in, WCHAR *out, size_t cap); /* FALSE si quedan menos de 2 */
void  FormatoTiempo(DWORD seg, WCHAR *out, size_t cap);           /* "mm:ss" o "h:mm:ss" */
void  Formatear(const WCHAR *plantilla, const WCHAR *a0, const WCHAR *a1, WCHAR *out, size_t cap); /* {0} {1} */

/* Búfer de texto que crece solo (T_Liberar al terminar) */
typedef struct { WCHAR *s; size_t n, cap; } Buf;
void  T_Agregar(Buf *t, const WCHAR *fmt, ...);
void  T_Liberar(Buf *t);

/* ---------- Rutas ---------- */
BOOL  Ruta_Unir(WCHAR *out, const WCHAR *carpeta, const WCHAR *nombre);
BOOL  Ruta_Conocida(const KNOWNFOLDERID *id, WCHAR *ruta, WCHAR *mostrar); /* ruta real y nombre del Explorador */
BOOL  Ruta_EsCarpeta(const WCHAR *ruta);
BOOL  Ruta_EsArchivo(const WCHAR *ruta);
BOOL  CarpetaEscribible(const WCHAR *carpeta);           /* crea y borra un archivo de prueba */

/* ---------- Archivos ---------- */
BOOL  Archivo_Escribir(const WCHAR *ruta, const void *datos, DWORD n, DWORD atributos); /* CREATE_NEW */
BOOL  Archivo_Leer(const WCHAR *ruta, BYTE **datos, DWORD *n, DWORD maximo);           /* HeapFree */
int   Utf8ConBom(const WCHAR *texto, BYTE **out);         /* \n -> \r\n, con BOM; HeapFree; -1 si falla */
int   Utf8(const WCHAR *texto, BYTE **out);               /* sin BOM y sin cambiar saltos; HeapFree */
WCHAR *DesdeUtf8(const BYTE *datos, DWORD n);             /* salta el BOM; HeapFree */
BOOL  PonerFechaFt(const WCHAR *ruta, ULONGLONG ftUtc);   /* creación, acceso y modificación */
BOOL  PonerFechaLocal(const WCHAR *ruta, const SYSTEMTIME *local);
BOOL  MandarAPapelera(const WCHAR *ruta);                 /* FALSE si no hay Papelera o se borró para siempre */

/* ---------- Lienzo para las imágenes BMP de evidencia (24 bits) ---------- */
typedef struct { int w, h; HDC dc; HBITMAP bmp; HGDIOBJ viejo; BYTE *bits; } Lienzo;
BOOL  Lienzo_Crear(Lienzo *l, int w, int h, COLORREF fondo);
void  Lienzo_Texto(Lienzo *l, const WCHAR *t, RECT r, int px, COLORREF c, BOOL sinSuavizado, UINT formato);
void  Lienzo_Trazo(Lienzo *l, const POINT *p, int n, int grosor, COLORREF c);
void  Lienzo_Elipse(Lienzo *l, int cx, int cy, int r, int grosor, COLORREF c);
int   Lienzo_Bytes(Lienzo *l, BYTE **out);                 /* archivo .bmp completo; HeapFree */
void  Lienzo_Liberar(Lienzo *l);

#endif

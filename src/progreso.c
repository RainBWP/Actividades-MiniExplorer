/* progreso.c - Progreso del alumno, manifiesto, limpieza, carpeta del caso y resultado */
#include "app.h"
#include "contenido.h"

static WCHAR g_datos[RUTA];                /* %LOCALAPPDATA%\DetectiveDigital */
static WCHAR g_progreso[RUTA];             /* ...\progreso_<archivo>.ini */
static WCHAR g_manifiesto[RUTA];           /* ...\manifest_<archivo>.txt */

static int Entero(const WCHAR *v) { return (int)wcstol(v, NULL, 10); }

#define MAX_PROGRESO   (256 * 1024)
#define MAX_MANIFIESTO (4 * 1024 * 1024)

const WCHAR *App_CarpetaDatos(void) { return g_datos; }

BOOL App_InitCarpetas(void)
{
    PWSTR local = NULL;
    if (FAILED(SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &local))) return FALSE;
    HRESULT hr = StringCchPrintfW(g_datos, RUTA, L"%ls\\DetectiveDigital", local);
    CoTaskMemFree(local);
    if (FAILED(hr)) return FALSE;
    if (!CreateDirectoryW(g_datos, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return FALSE;
    return TRUE;
}

void Progreso_Rutas(const WCHAR *archivo)
{
    StringCchPrintfW(g_progreso, RUTA, L"%ls\\progreso_%ls.ini", g_datos, archivo);
    StringCchPrintfW(g_manifiesto, RUTA, L"%ls\\manifest_%ls.txt", g_datos, archivo);
}

/* ================= Progreso (key=value, UTF-8 con BOM, crc al final) ================= */

static DWORD CrcConSal(const BYTE *datos, size_t n)
{
    BYTE *sal = NULL;
    int ns = Utf8(SAL_PROGRESO, &sal);
    DWORD crc = Crc32(datos, n, 0);
    if (ns > 0) crc = Crc32(sal, (size_t)ns, crc);
    if (sal) HeapFree(GetProcessHeap(), 0, sal);
    return crc;
}

static void FechaTexto(const SYSTEMTIME *f, BOOL hay, WCHAR *out, size_t cap)
{
    if (!hay) { out[0] = 0; return; }
    StringCchPrintfW(out, cap, L"%04u-%02u-%02u %02u:%02u:%02u", f->wYear, f->wMonth, f->wDay,
                     f->wHour, f->wMinute, f->wSecond);
}

BOOL Progreso_Guardar(const Juego *j)
{
    if (!g_progreso[0]) return FALSE;
    Buf t = { NULL, 0, 0 };
    WCHAR ini[32], fin[32];
    FechaTexto(&j->inicio, TRUE, ini, N(ini));
    FechaTexto(&j->fin, j->hayFin, fin, N(fin));
    int pant = j->pantalla == PANT_RESULTADOS ? 2 : j->pantalla == PANT_BONUS ? 3 : 1;
    T_Agregar(&t, L"version=2\r\nnombre=%ls\r\narchivo=%ls\r\ncaso=%ls\r\ncaso_mostrar=%ls\r\nhex=%ls\r\n",
              j->nombre, j->archivo, j->caso, j->casoMostrar, j->d.hex);
    T_Agregar(&t, L"pantalla=%d\r\nactual=%d\r\ninicio=%ls\r\nfin=%ls\r\nlimpio=%d\r\n",
              pant, j->actual, ini, fin, j->limpio ? 1 : 0);
    for (int i = 1; i <= NUM_RETOS; i++)
        T_Agregar(&t, L"r%02d=%lu,%d,%d,%d\r\n", i, j->reg[i].seg, j->reg[i].pistas, j->reg[i].fallos,
                  (int)j->reg[i].estado);
    for (int i = 1; i <= NUM_RETOS; i++)
        T_Agregar(&t, L"n%02d=%ls|%ls\r\n", i, j->d.nom[i][0], j->d.nom[i][1]);
    T_Agregar(&t, L"frase=%ls\r\nletras=%ls\r\nmeta=%ls\r\nclaves=", j->d.frase, j->d.letras, j->d.meta);
    for (int i = 1; i <= NUM_RETOS; i++) T_Agregar(&t, i > 1 ? L",%ls" : L"%ls", j->d.clave[i]);
    T_Agregar(&t, L"\r\nnums=%d,%d,%d,%d\r\np08=", j->d.p7anio, j->d.p9num, j->d.p15anio, j->d.p16num);
    for (int i = 0; i < 8; i++) T_Agregar(&t, i ? L",%ls" : L"%ls", j->d.p8suf[i]);
    T_Agregar(&t, L"\r\np08f=");
    for (int i = 0; i < 8; i++) T_Agregar(&t, i ? L",%llu" : L"%llu", j->d.p8ft[i]);
    T_Agregar(&t, L"\r\np11=");
    for (int i = 0; i < 5; i++) T_Agregar(&t, i ? L",%d" : L"%d", j->d.p11num[i]);
    T_Agregar(&t, L"\r\np11h=");
    for (int i = 0; i < 5; i++) T_Agregar(&t, i ? L",%ls" : L"%ls", j->d.p11md5[i]);
    T_Agregar(&t, L"\r\np14=%d\r\np16=", j->d.p14modo);
    for (int i = 0; i < 10; i++) T_Agregar(&t, i ? L",%d" : L"%d", j->d.p16tam[i]);
    T_Agregar(&t, L"\r\np16m=%d\r\nb3=%d,%d,%d\r\n", j->d.p16mayor, j->d.b3tam[0], j->d.b3tam[1], j->d.b3tam[2]);
    if (!t.s) return FALSE;

    BYTE *u = NULL;
    int n = Utf8(t.s, &u);
    HeapFree(GetProcessHeap(), 0, t.s);
    if (n < 0) return FALSE;
    char pie[32];
    int np = wsprintfA(pie, "crc=%08lX\r\n", CrcConSal(u, (size_t)n));

    WCHAR tmp[RUTA];
    StringCchPrintfW(tmp, RUTA, L"%ls.tmp", g_progreso);
    BOOL ok = FALSE;
    HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD e1 = 0, e2 = 0, e3 = 0;
        static const BYTE bom[3] = { 0xEF, 0xBB, 0xBF };
        ok = WriteFile(h, bom, 3, &e1, NULL) && WriteFile(h, u, (DWORD)n, &e2, NULL) &&
             WriteFile(h, pie, (DWORD)np, &e3, NULL) && e2 == (DWORD)n && e3 == (DWORD)np;
        CloseHandle(h);
        ok = ok && MoveFileExW(tmp, g_progreso, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!ok) DeleteFileW(tmp);
    }
    HeapFree(GetProcessHeap(), 0, u);
    return ok;
}

/* Lee "a,b,c" como enteros */
static void LeerEnteros(const WCHAR *v, int *out, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = (int)wcstol(v, (WCHAR **)&v, 10);
        if (*v == L',') v++;
        else { for (i++; i < n; i++) out[i] = 0; break; }
    }
}

static void LeerFecha(const WCHAR *v, SYSTEMTIME *f, BOOL *hay)
{
    int a = 0, m = 0, d = 0, h = 0, mi = 0, s = 0;
    ZeroMemory(f, sizeof *f);
    *hay = swscanf(v, L"%d-%d-%d %d:%d:%d", &a, &m, &d, &h, &mi, &s) == 6;
    if (*hay) {
        f->wYear = (WORD)a; f->wMonth = (WORD)m; f->wDay = (WORD)d;
        f->wHour = (WORD)h; f->wMinute = (WORD)mi; f->wSecond = (WORD)s;
    }
}

/* Copia la parte k (0, 1, ...) de "a<sep>b<sep>c" */
static void Parte(const WCHAR *v, WCHAR sep, int k, WCHAR *out, size_t cap)
{
    for (int i = 0; i < k && v; i++) { v = wcschr(v, sep); if (v) v++; }
    size_t n = 0;
    if (v) while (v[n] && v[n] != sep) n++;
    if (n >= cap) n = cap - 1;
    if (v) memcpy(out, v, n * sizeof(WCHAR));
    out[n] = 0;
}

EstadoProgreso Progreso_Cargar(Juego *j)
{
    BYTE *b = NULL;
    DWORD n = 0;
    if (!g_progreso[0] || !Ruta_EsArchivo(g_progreso)) return PRG_NO_EXISTE;
    if (!Archivo_Leer(g_progreso, &b, &n, MAX_PROGRESO)) return PRG_CORRUPTO;
    DWORD ini = (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) ? 3 : 0;

    /* La última línea es crc=XXXXXXXX y cubre todo lo anterior */
    EstadoProgreso res = PRG_CORRUPTO;
    DWORD pos = n;
    while (pos > ini && (b[pos - 1] == '\n' || b[pos - 1] == '\r')) pos--;
    DWORD lin = pos;
    while (lin > ini && b[lin - 1] != '\n') lin--;
    if (pos - lin == 12 && memcmp(b + lin, "crc=", 4) == 0) {
        char hex[9];
        memcpy(hex, b + lin + 4, 8);
        hex[8] = 0;
        DWORD guardado = strtoul(hex, NULL, 16);
        if (CrcConSal(b + ini, lin - ini) == guardado) res = PRG_OK;
    }
    if (res != PRG_OK) { HeapFree(GetProcessHeap(), 0, b); return res; }

    WCHAR *texto = DesdeUtf8(b + ini, lin - ini);
    HeapFree(GetProcessHeap(), 0, b);
    if (!texto) return PRG_CORRUPTO;

    HINSTANCE hInst = j->hInst;
    HWND hwnd = j->hwnd;
    ZeroMemory(j, sizeof *j);
    j->hInst = hInst;
    j->hwnd = hwnd;
    j->limpiezaPendientes = -1;
    int version = 0, pant = 1;
    WCHAR *ctx = NULL;
    for (WCHAR *l = wcstok(texto, L"\r\n", &ctx); l; l = wcstok(NULL, L"\r\n", &ctx)) {
        WCHAR *v = wcschr(l, L'=');
        if (!v) continue;
        *v++ = 0;
        if (!wcscmp(l, L"version")) version = Entero(v);
        else if (!wcscmp(l, L"nombre")) Cad_Copiar(j->nombre, N(j->nombre), v);
        else if (!wcscmp(l, L"archivo")) Cad_Copiar(j->archivo, N(j->archivo), v);
        else if (!wcscmp(l, L"caso")) Cad_Copiar(j->caso, N(j->caso), v);
        else if (!wcscmp(l, L"caso_mostrar")) Cad_Copiar(j->casoMostrar, N(j->casoMostrar), v);
        else if (!wcscmp(l, L"hex")) Cad_Copiar(j->d.hex, N(j->d.hex), v);
        else if (!wcscmp(l, L"pantalla")) pant = Entero(v);
        else if (!wcscmp(l, L"actual")) j->actual = Entero(v);
        else if (!wcscmp(l, L"inicio")) { BOOL hay; LeerFecha(v, &j->inicio, &hay); }
        else if (!wcscmp(l, L"fin")) LeerFecha(v, &j->fin, &j->hayFin);
        else if (!wcscmp(l, L"limpio")) j->limpio = Entero(v) != 0;
        else if (!wcscmp(l, L"frase")) Cad_Copiar(j->d.frase, N(j->d.frase), v);
        else if (!wcscmp(l, L"letras")) Cad_Copiar(j->d.letras, N(j->d.letras), v);
        else if (!wcscmp(l, L"meta")) Cad_Copiar(j->d.meta, N(j->d.meta), v);
        else if (!wcscmp(l, L"claves")) for (int i = 1; i <= NUM_RETOS; i++) Parte(v, L',', i - 1, j->d.clave[i], 16);
        else if (!wcscmp(l, L"nums")) {
            int x[4] = { 0, 0, 0, 0 };
            LeerEnteros(v, x, 4);
            j->d.p7anio = x[0]; j->d.p9num = x[1]; j->d.p15anio = x[2]; j->d.p16num = x[3];
        }
        else if (!wcscmp(l, L"p08")) for (int i = 0; i < 8; i++) Parte(v, L',', i, j->d.p8suf[i], 4);
        else if (!wcscmp(l, L"p08f")) {
            const WCHAR *p = v;
            for (int i = 0; i < 8; i++) {
                j->d.p8ft[i] = wcstoull(p, (WCHAR **)&p, 10);
                if (*p == L',') p++;
            }
        }
        else if (!wcscmp(l, L"p11")) LeerEnteros(v, j->d.p11num, 5);
        else if (!wcscmp(l, L"p11h")) for (int i = 0; i < 5; i++) Parte(v, L',', i, j->d.p11md5[i], 33);
        else if (!wcscmp(l, L"p14")) j->d.p14modo = Entero(v);
        else if (!wcscmp(l, L"p16")) LeerEnteros(v, j->d.p16tam, 10);
        else if (!wcscmp(l, L"p16m")) j->d.p16mayor = Entero(v);
        else if (!wcscmp(l, L"b3")) LeerEnteros(v, j->d.b3tam, 3);
        else if (l[0] == L'r' && iswdigit(l[1]) && iswdigit(l[2]) && !l[3]) {
            int i = Entero(l + 1), x[4] = { 0, 0, 0, 0 };
            if (i < 1 || i > NUM_RETOS) continue;
            LeerEnteros(v, x, 4);
            j->reg[i].seg = (DWORD)(x[0] < 0 ? 0 : x[0]);
            j->reg[i].pistas = x[1] & 3;
            j->reg[i].fallos = x[2] < 0 ? 0 : x[2];
            j->reg[i].estado = (x[3] == 1) ? EST_RESUELTO : (x[3] == 2) ? EST_SALTADO : EST_PENDIENTE;
        }
        else if (l[0] == L'n' && iswdigit(l[1]) && iswdigit(l[2]) && !l[3]) {
            int i = Entero(l + 1);
            if (i < 1 || i > NUM_RETOS) continue;
            Parte(v, L'|', 0, j->d.nom[i][0], NOM_LEN);
            Parte(v, L'|', 1, j->d.nom[i][1], NOM_LEN);
        }
    }
    HeapFree(GetProcessHeap(), 0, texto);
    if ((version != 1 && version != 2) || !j->nombre[0] || !j->caso[0] || j->actual < 1 || j->actual > NUM_RETOS)
        return PRG_CORRUPTO;
    if (version == 1) Juego_DatosV1(&j->d);      /* partida de antes de las contraseñas al azar */
    else if (!j->d.frase[0] || wcslen(j->d.letras) != NUM_PUZZLES) return PRG_CORRUPTO;
    if (wcslen(j->d.meta) != NUM_PUZZLES) Cad_Copiar(j->d.meta, N(j->d.meta), j->d.letras);
    j->pantalla = pant == 2 ? PANT_RESULTADOS : pant == 3 ? PANT_BONUS : PANT_PUZZLE;
    return PRG_OK;
}

BOOL Progreso_Borrar(void)
{
    return g_progreso[0] && (DeleteFileW(g_progreso) || GetLastError() == ERROR_FILE_NOT_FOUND);
}

/* ================= Manifiesto =================
   manifest_<archivo>.txt, UTF-8 con BOM, una línea por elemento creado:
     A|<md5>|ruta  archivo      C|-|ruta  carpeta      P|<md5>|ruta  archivo mandado a la Papelera */

typedef struct { WCHAR tipo; WCHAR md5[33]; WCHAR ruta[RUTA]; BOOL quedar; } Entrada;

static BOOL EscribirLinea(HANDLE h, WCHAR tipo, const WCHAR *md5, const WCHAR *ruta)
{
    WCHAR linea[RUTA + 48];
    BYTE *u = NULL;
    DWORD escritos = 0;
    if (FAILED(StringCchPrintfW(linea, N(linea), L"%lc|%ls|%ls\r\n", tipo, (md5 && md5[0]) ? md5 : L"-", ruta)))
        return FALSE;
    int n = Utf8(linea, &u);
    if (n <= 0) return FALSE;
    BOOL ok = WriteFile(h, u, (DWORD)n, &escritos, NULL) && escritos == (DWORD)n;
    HeapFree(GetProcessHeap(), 0, u);
    return ok;
}

BOOL Manifiesto_Agregar(WCHAR tipo, const WCHAR *md5, const WCHAR *ruta)
{
    if (!g_manifiesto[0]) return FALSE;
    HANDLE h = CreateFileW(g_manifiesto, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    LARGE_INTEGER tam;
    if (GetFileSizeEx(h, &tam) && tam.QuadPart == 0) {      /* nuevo: primero el BOM */
        static const BYTE bom[3] = { 0xEF, 0xBB, 0xBF };
        DWORD e = 0;
        WriteFile(h, bom, 3, &e, NULL);
    }
    BOOL ok = EscribirLinea(h, tipo, md5, ruta);
    CloseHandle(h);
    return ok;
}

/* Lee el manifiesto completo (liberar con HeapFree) */
static Entrada *Manifiesto_Leer(int *num)
{
    BYTE *b = NULL;
    DWORD n = 0;
    *num = 0;
    if (!g_manifiesto[0] || !Archivo_Leer(g_manifiesto, &b, &n, MAX_MANIFIESTO)) return NULL;
    WCHAR *texto = DesdeUtf8(b, n);
    HeapFree(GetProcessHeap(), 0, b);
    if (!texto) return NULL;
    int lineas = 1;
    for (WCHAR *p = texto; *p; p++) if (*p == L'\n') lineas++;
    Entrada *e = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)lineas * sizeof(Entrada));
    if (e) {
        WCHAR *ctx = NULL;
        for (WCHAR *l = wcstok(texto, L"\r\n", &ctx); l; l = wcstok(NULL, L"\r\n", &ctx)) {
            if (!(l[0] == L'A' || l[0] == L'C' || l[0] == L'P') || l[1] != L'|' || *num >= lineas) continue;
            WCHAR *barra = wcschr(l + 2, L'|');
            if (!barra || !barra[1]) continue;
            *barra = 0;
            e[*num].tipo = l[0];
            Cad_Copiar(e[*num].md5, 33, wcscmp(l + 2, L"-") ? l + 2 : L"");
            Cad_Copiar(e[*num].ruta, RUTA, barra + 1);
            (*num)++;
        }
    }
    HeapFree(GetProcessHeap(), 0, texto);
    return e;
}

BOOL Manifiesto_Contiene(const WCHAR *ruta)
{
    WCHAR md5[33];
    return Manifiesto_Md5(ruta, md5);
}

/* TRUE si la ruta está en el manifiesto; md5 queda vacío si es carpeta */
BOOL Manifiesto_Md5(const WCHAR *ruta, WCHAR md5[33])
{
    int n = 0;
    BOOL si = FALSE;
    md5[0] = 0;
    Entrada *e = Manifiesto_Leer(&n);
    for (int i = n - 1; e && i >= 0 && !si; i--) {
        if (Cad_IgualSinMayus(e[i].ruta, ruta)) {
            si = TRUE;
            Cad_Copiar(md5, 33, e[i].md5);
        }
    }
    if (e) HeapFree(GetProcessHeap(), 0, e);
    return si;
}

/* Carpeta que contiene la ruta */
static void CarpetaDe(const WCHAR *ruta, WCHAR *out)
{
    Cad_Copiar(out, RUTA, ruta);
    WCHAR *b = wcsrchr(out, L'\\');
    if (b) *b = 0;
}

/* Busca en la carpeta del archivo uno normal (no carpeta, <= 2 MB) con ese md5. Escribe su ruta. */
static BOOL BuscarPorMd5(const WCHAR *ruta, const WCHAR *md5, WCHAR *encontrado)
{
    WCHAR carpeta[RUTA];
    CarpetaDe(ruta, carpeta);
    return Carpeta_BuscarMd5(carpeta, md5, encontrado);
}

BOOL Carpeta_BuscarMd5(const WCHAR *carpeta, const WCHAR *md5, WCHAR *encontrado)
{
    WCHAR patron[RUTA];
    if (!md5 || !md5[0]) return FALSE;
    if (!Ruta_Unir(patron, carpeta, L"*")) return FALSE;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW(patron, &fd);
    if (f == INVALID_HANDLE_VALUE) return FALSE;
    BOOL si = FALSE;
    do {
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (fd.nFileSizeHigh || fd.nFileSizeLow > 2 * 1024 * 1024) continue;
        WCHAR candidata[RUTA], h[33];
        if (!Ruta_Unir(candidata, carpeta, fd.cFileName)) continue;
        if (Md5Archivo(candidata, h) && !wcscmp(h, md5)) {
            Cad_Copiar(encontrado, RUTA, candidata);
            si = TRUE;
        }
    } while (!si && FindNextFileW(f, &fd));
    FindClose(f);
    return si;
}

BOOL Presente(const WCHAR *ruta)
{
    WCHAR md5[33], encontrado[RUTA];
    if (Ruta_EsArchivo(ruta)) return TRUE;
    if (Ruta_EsCarpeta(ruta)) return TRUE;
    return Manifiesto_Md5(ruta, md5) && BuscarPorMd5(ruta, md5, encontrado);
}

static BOOL BorrarArchivo(const WCHAR *ruta)
{
    SetFileAttributesW(ruta, FILE_ATTRIBUTE_NORMAL);       /* primero quita oculto/solo lectura */
    for (int intento = 0; intento < 3; intento++) {
        if (DeleteFileW(ruta)) return TRUE;
        Sleep(60);
    }
    return FALSE;
}

static int PorLargoDesc(const void *a, const void *b)
{
    const Entrada *x = *(const Entrada * const *)a, *y = *(const Entrada * const *)b;
    size_t lx = wcslen(x->ruta), ly = wcslen(y->ruta);
    return lx < ly ? 1 : lx > ly ? -1 : 0;
}

/* Borra SOLO lo que está en el manifiesto: archivos primero, luego carpetas de la más profunda
   a la más alta. Lo que no se pudo (o sigue en la Papelera) se queda en el manifiesto. */
int Limpieza_Ejecutar(void)
{
    int n = 0, pendientes = 0, nc = 0;
    Entrada *e = Manifiesto_Leer(&n);
    if (!e) {
        if (g_manifiesto[0]) DeleteFileW(g_manifiesto);
        return 0;
    }
    /* 1. Archivos */
    for (int i = 0; i < n; i++) {
        if (e[i].tipo == L'C') { nc++; continue; }
        DWORD at = GetFileAttributesW(e[i].ruta);
        if (at != INVALID_FILE_ATTRIBUTES) {
            if (at & FILE_ATTRIBUTE_DIRECTORY) continue;           /* ya no es nuestro archivo */
            if (!BorrarArchivo(e[i].ruta)) e[i].quedar = TRUE;
            continue;
        }
        /* No está en su lugar: ¿lo renombraron en la misma carpeta? (mismo md5) */
        WCHAR otra[RUTA];
        BOOL alguno = FALSE;
        while (BuscarPorMd5(e[i].ruta, e[i].md5, otra)) {
            alguno = TRUE;
            if (!BorrarArchivo(otra)) { e[i].quedar = TRUE; break; }
        }
        /* Uno de la Papelera que no apareció puede seguir ahí: se recuerda, sin contar como pendiente */
        if (!alguno && e[i].tipo == L'P') e[i].quedar = TRUE;
    }
    /* 2. Carpetas, de la más profunda a la más alta */
    Entrada **c = HeapAlloc(GetProcessHeap(), 0, (size_t)(nc ? nc : 1) * sizeof(Entrada *));
    if (c) {
        int k = 0;
        for (int i = 0; i < n; i++) if (e[i].tipo == L'C') c[k++] = &e[i];
        qsort(c, (size_t)k, sizeof c[0], PorLargoDesc);
        for (int i = 0; i < k; i++) {
            if (!Ruta_EsCarpeta(c[i]->ruta)) continue;
            SetFileAttributesW(c[i]->ruta, FILE_ATTRIBUTE_NORMAL);   /* quita el atributo oculto */
            if (!RemoveDirectoryW(c[i]->ruta)) c[i]->quedar = TRUE;    /* tiene algo que no es nuestro */
        }
        HeapFree(GetProcessHeap(), 0, c);
    }
    /* 3. Reescribe el manifiesto solo con lo que quedó */
    HANDLE h = INVALID_HANDLE_VALUE;
    for (int i = 0; i < n; i++) {
        if (!e[i].quedar) continue;
        if (!(e[i].tipo == L'P' && !Ruta_EsArchivo(e[i].ruta))) pendientes++;
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileW(g_manifiesto, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (h == INVALID_HANDLE_VALUE) break;
            static const BYTE bom[3] = { 0xEF, 0xBB, 0xBF };
            DWORD w = 0;
            WriteFile(h, bom, 3, &w, NULL);
        }
        EscribirLinea(h, e[i].tipo, e[i].md5, e[i].ruta);
    }
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    else DeleteFileW(g_manifiesto);
    HeapFree(GetProcessHeap(), 0, e);
    return pendientes;
}

/* ================= Carpeta del caso ================= */

/* Intenta crear Caso_<archivo>_<hex> dentro de base; TRUE si quedó creada y se puede escribir */
static BOOL CrearCasoEn(Juego *j, const WCHAR *base, const WCHAR *mostrar)
{
    for (int intento = 0; intento < 20; intento++) {
        WCHAR nombre[96], ruta[RUTA];
        if (intento > 0 || !j->d.hex[0]) StringCchPrintfW(j->d.hex, N(j->d.hex), L"%04x", Azar(0x10000));
        StringCchPrintfW(nombre, N(nombre), L"Caso_%ls_%ls", j->archivo, j->d.hex);
        if (!Ruta_Unir(ruta, base, nombre) || wcslen(ruta) > MAX_PATH - 80) return FALSE;
        if (!CreateDirectoryW(ruta, NULL)) {
            if (GetLastError() == ERROR_ALREADY_EXISTS) continue;      /* nombre ocupado: otro hex */
            return FALSE;                                               /* sin permiso (Defender, etc.) */
        }
        if (!CarpetaEscribible(ruta)) { RemoveDirectoryW(ruta); return FALSE; }
        Manifiesto_Agregar(L'C', NULL, ruta);
        Cad_Copiar(j->caso, N(j->caso), ruta);
        StringCchPrintfW(j->casoMostrar, N(j->casoMostrar), L"%ls \x203A %ls", mostrar, nombre);
        return TRUE;
    }
    return FALSE;
}

/* Documentos; si Defender (acceso controlado) lo bloquea, Descargas; luego la carpeta del usuario */
BOOL Caso_Crear(Juego *j)
{
    const KNOWNFOLDERID *ids[3] = { &FOLDERID_Documents, &FOLDERID_Downloads, &FOLDERID_Profile };
    for (int i = 0; i < 3; i++) {
        WCHAR base[RUTA], mostrar[64];
        if (!Ruta_Conocida(ids[i], base, mostrar)) continue;
        if (CrearCasoEn(j, base, mostrar)) return TRUE;
    }
    return FALSE;
}

BOOL Caso_Asegurar(Juego *j)
{
    if (Ruta_EsCarpeta(j->caso)) return TRUE;
    /* La borraron: se vuelve a crear en el mismo lugar o, si no se puede, en otro */
    if (CreateDirectoryW(j->caso, NULL) && CarpetaEscribible(j->caso)) {
        if (!Manifiesto_Contiene(j->caso)) Manifiesto_Agregar(L'C', NULL, j->caso);
        return TRUE;
    }
    return Caso_Crear(j);
}

/* ================= Resultado (Escritorio; si no se puede, Descargas) ================= */

static void Fila(Buf *t, const WCHAR *num, int id, const Registro *r)
{
    WCHAR tiempo[16], pistas[8], fallos[8], titulo[64];
    const WCHAR *estado = r->estado == EST_RESUELTO ? RES_RESUELTO : r->estado == EST_SALTADO ? RES_SALTADO : RES_PENDIENTE;
    Cad_Copiar(titulo, N(titulo), Puzzle_Titulo(id));
    if (r->estado == EST_PENDIENTE && r->seg == 0) {
        Cad_Copiar(tiempo, N(tiempo), RES_VACIO);
        Cad_Copiar(pistas, N(pistas), RES_VACIO);
        Cad_Copiar(fallos, N(fallos), RES_VACIO);
    } else {
        FormatoTiempo(r->seg, tiempo, N(tiempo));
        StringCchPrintfW(pistas, N(pistas), L"%d", ((r->pistas & 1) ? 1 : 0) + ((r->pistas & 2) ? 1 : 0));
        StringCchPrintfW(fallos, N(fallos), L"%d", r->fallos);
    }
    T_Agregar(t, RES_FILA, num, titulo, tiempo, pistas, fallos, estado);
}

static BOOL EscribirResultado(const WCHAR *ruta, const BYTE *d, DWORD n)
{
    HANDLE h = CreateFileW(ruta, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    DWORD e = 0;
    BOOL ok = WriteFile(h, d, n, &e, NULL) && e == n;
    CloseHandle(h);
    return ok;
}

/* ¿Es un resultado de la app? (su primera línea es la marca) */
static BOOL EsResultado(const WCHAR *ruta)
{
    BYTE *b = NULL;
    DWORD n = 0;
    if (!Archivo_Leer(ruta, &b, &n, 64 * 1024)) return FALSE;
    WCHAR *t = DesdeUtf8(b, n);
    HeapFree(GetProcessHeap(), 0, b);
    if (!t) return FALSE;
    WCHAR *fin = wcspbrk(t, L"\r\n");
    if (fin) *fin = 0;
    BOOL si = wcscmp(t, MARCA_RESULTADO) == 0;
    HeapFree(GetProcessHeap(), 0, t);
    return si;
}

BOOL Resultado_Guardar(const Juego *j, WCHAR *mostrar, size_t cap)
{
    Buf t = { NULL, 0, 0 };
    WCHAR total[16];
    DWORD suma = 0;
    for (int i = 1; i <= PUZ_META; i++) suma += j->reg[i].seg;
    FormatoTiempo(suma, total, N(total));
    T_Agregar(&t, L"%ls\n", MARCA_RESULTADO);
    T_Agregar(&t, RES_NOMBRE, j->nombre);
    T_Agregar(&t, RES_INICIO, j->inicio.wDay, j->inicio.wMonth, j->inicio.wYear, j->inicio.wHour, j->inicio.wMinute);
    if (j->hayFin) T_Agregar(&t, RES_FIN, j->fin.wDay, j->fin.wMonth, j->fin.wYear, j->fin.wHour, j->fin.wMinute);
    else T_Agregar(&t, RES_SIN_FIN);
    T_Agregar(&t, RES_TOTAL, total);
    T_Agregar(&t, RES_CABECERA);
    for (int i = 1; i <= PUZ_META; i++) {
        WCHAR num[8];
        StringCchPrintfW(num, N(num), L"%d", i);
        Fila(&t, num, i, &j->reg[i]);
    }
    int bonus = 0;
    for (int i = 0; i < NUM_BONUS; i++) if (j->reg[PUZ_B1 + i].estado != EST_PENDIENTE) bonus++;
    T_Agregar(&t, RES_BONUS, bonus, NUM_BONUS);
    for (int i = 0; i < NUM_BONUS; i++) {
        WCHAR num[8];
        StringCchPrintfW(num, N(num), RES_BONUS_NUM, i + 1);
        Fila(&t, num, PUZ_B1 + i, &j->reg[PUZ_B1 + i]);
    }
    if (!t.s) return FALSE;
    BYTE *u = NULL;
    int n = Utf8ConBom(t.s, &u);
    T_Liberar(&t);
    if (n < 0) return FALSE;

    const KNOWNFOLDERID *ids[2] = { &FOLDERID_Desktop, &FOLDERID_Downloads };
    BOOL ok = FALSE;
    for (int c = 0; c < 2 && !ok; c++) {
        WCHAR base[RUTA], nomCarpeta[64];
        if (!Ruta_Conocida(ids[c], base, nomCarpeta)) continue;
        for (int k = 1; k <= 9 && !ok; k++) {
            WCHAR nombre[64], ruta[RUTA];
            if (k == 1) StringCchPrintfW(nombre, N(nombre), L"resultado_%ls.txt", j->archivo);
            else StringCchPrintfW(nombre, N(nombre), L"resultado_%ls_%d.txt", j->archivo, k);
            if (!Ruta_Unir(ruta, base, nombre)) break;
            /* Solo se sobrescribe un resultado de la app; si el nombre es de otro archivo, se usa _2.._9 */
            if (GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES && !EsResultado(ruta)) continue;
            if (EscribirResultado(ruta, u, (DWORD)n)) {
                ok = TRUE;
                StringCchPrintfW(mostrar, cap, L"%ls \x203A %ls", nomCarpeta, nombre);
            } else {
                break;                                   /* sin permiso en esta carpeta: la siguiente */
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, u);
    if (!ok) mostrar[0] = 0;
    return ok;
}

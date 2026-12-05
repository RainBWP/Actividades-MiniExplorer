/* util.c - Utilidades: azar, hashes, cadenas, normalización y rutas */
#include "app.h"

/* ================= Azar (BCryptGenRandom) ================= */

void Azar_Bytes(void *buf, ULONG n)
{
    if (!BCRYPT_SUCCESS(BCryptGenRandom(NULL, (PUCHAR)buf, n, BCRYPT_USE_SYSTEM_PREFERRED_RNG))) {
        /* Respaldo muy improbable: xorshift sembrado con el reloj */
        static ULONGLONG x = 0;
        if (!x) x = GetTickCount64() ^ ((ULONGLONG)GetCurrentProcessId() << 32) ^ 0x9E3779B97F4A7C15ULL;
        for (ULONG i = 0; i < n; i++) {
            x ^= x << 13; x ^= x >> 7; x ^= x << 17;
            ((BYTE *)buf)[i] = (BYTE)x;
        }
    }
}

UINT Azar(UINT n)
{
    if (n <= 1) return 0;
    UINT limite = 0xFFFFFFFFu - (0xFFFFFFFFu % n);   /* evita sesgo */
    UINT r;
    do { Azar_Bytes(&r, sizeof r); } while (r >= limite);
    return r % n;
}

int AzarRango(int a, int b)
{
    return (b <= a) ? a : a + (int)Azar((UINT)(b - a + 1));
}

void Barajar(int *v, int n)
{
    for (int i = n - 1; i > 0; i--) {
        int j = (int)Azar((UINT)(i + 1));
        int t = v[i]; v[i] = v[j]; v[j] = t;
    }
}

/* ================= Hashes ================= */

/* MD5 por partes: abre el proveedor una vez por hash */
typedef struct { BCRYPT_ALG_HANDLE alg; BCRYPT_HASH_HANDLE h; } Md5Ctx;

static BOOL Md5_Abrir(Md5Ctx *c)
{
    c->alg = NULL; c->h = NULL;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&c->alg, BCRYPT_MD5_ALGORITHM, NULL, 0))) return FALSE;
    if (!BCRYPT_SUCCESS(BCryptCreateHash(c->alg, &c->h, NULL, 0, NULL, 0, 0))) {
        BCryptCloseAlgorithmProvider(c->alg, 0);
        return FALSE;
    }
    return TRUE;
}

static BOOL Md5_Cerrar(Md5Ctx *c, BYTE dig[16], BOOL terminar)
{
    BOOL ok = !terminar || BCRYPT_SUCCESS(BCryptFinishHash(c->h, dig, 16, 0));
    BCryptDestroyHash(c->h);
    BCryptCloseAlgorithmProvider(c->alg, 0);
    return ok;
}

BOOL Md5Bytes(const BYTE *datos, ULONG n, BYTE dig[16])
{
    Md5Ctx c;
    if (!Md5_Abrir(&c)) return FALSE;
    BOOL ok = BCRYPT_SUCCESS(BCryptHashData(c.h, (PUCHAR)datos, n, 0));
    return Md5_Cerrar(&c, dig, ok) && ok;
}

void Md5Hex(const BYTE dig[16], WCHAR hex[33])
{
    static const WCHAR d16[] = L"0123456789abcdef";
    for (int i = 0; i < 16; i++) {
        hex[i * 2]     = d16[dig[i] >> 4];
        hex[i * 2 + 1] = d16[dig[i] & 15];
    }
    hex[32] = 0;
}

BOOL Md5Archivo(const WCHAR *ruta, WCHAR hex[33])
{
    BYTE buf[16384], dig[16];
    DWORD leidos = 0;
    BOOL ok = TRUE;
    hex[0] = 0;
    HANDLE h = CreateFileW(ruta, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    Md5Ctx c;
    if (!Md5_Abrir(&c)) { CloseHandle(h); return FALSE; }
    while (ok && ReadFile(h, buf, sizeof buf, &leidos, NULL) && leidos > 0)
        ok = BCRYPT_SUCCESS(BCryptHashData(c.h, buf, leidos, 0));
    CloseHandle(h);
    if (!Md5_Cerrar(&c, dig, ok) || !ok) return FALSE;
    Md5Hex(dig, hex);
    return TRUE;
}

DWORD Crc32(const BYTE *datos, size_t n, DWORD crc)
{
    static DWORD tabla[256];
    static BOOL lista = FALSE;
    if (!lista) {
        for (DWORD i = 0; i < 256; i++) {
            DWORD c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            tabla[i] = c;
        }
        lista = TRUE;
    }
    crc = ~crc;
    for (size_t i = 0; i < n; i++) crc = tabla[(crc ^ datos[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

/* ================= Cadenas ================= */

void Cad_Copiar(WCHAR *dst, size_t cap, const WCHAR *src)
{
    if (!cap) return;
    StringCchCopyW(dst, cap, src ? src : L"");
}

void Cad_Recortar(WCHAR *s)
{
    size_t n = wcslen(s), ini = 0;
    while (ini < n && iswspace(s[ini])) ini++;
    while (n > ini && iswspace(s[n - 1])) n--;
    if (ini) memmove(s, s + ini, (n - ini) * sizeof(WCHAR));
    s[n - ini] = 0;
}

BOOL Cad_IgualSinMayus(const WCHAR *a, const WCHAR *b)
{
    return CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL;
}

/* Vocal sin acento (la ñ se queda); 0 si no es vocal acentuada */
static WCHAR SinAcento(WCHAR c)
{
    static const WCHAR con[] = L"áàâäÁÀÂÄéèêëÉÈÊËíìîïÍÌÎÏóòôöÓÒÔÖúùûüÚÙÛÜ";
    static const WCHAR sin[] = L"aaaaAAAAeeeeEEEEiiiiIIIIooooOOOOuuuuUUUU";
    const WCHAR *q = wcschr(con, c);
    return (q && c) ? sin[q - con] : 0;
}

/* Sin espacios (al inicio, al final ni en medio), MAYÚSCULAS y sin acentos. La Ñ se deja. */
void NormalizarClave(const WCHAR *in, WCHAR *out, size_t cap)
{
    size_t k = 0;
    if (!cap) return;
    for (const WCHAR *p = in; *p && k + 1 < cap; p++) {
        WCHAR c = *p;
        if (iswspace(c) || c == 0x00A0) continue;
        WCHAR s = SinAcento(c);
        out[k++] = s ? s : c;
    }
    out[k] = 0;
    CharUpperBuffW(out, (DWORD)k);
}

BOOL EsNumero(const WCHAR *s)
{
    if (!s || !*s) return FALSE;
    for (; *s; s++) if (*s < L'0' || *s > L'9') return FALSE;
    return TRUE;
}

/* Nombre para archivos: sin acentos (ñ -> n), solo letras y números de ASCII, espacios -> "_", 30 máx. */
BOOL NombreParaArchivo(const WCHAR *in, WCHAR *out, size_t cap)
{
    size_t k = 0, limite = cap - 1 < 30 ? cap - 1 : 30;
    BOOL guion = FALSE;
    if (!cap) return FALSE;
    for (const WCHAR *p = in; *p && k < limite; p++) {
        WCHAR c = *p, s = SinAcento(c);
        if (s) c = s;
        else if (c == L'ñ') c = L'n';
        else if (c == L'Ñ') c = L'N';
        BOOL valido = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9');
        if (valido) {
            if (guion && k > 0 && k + 1 < limite) out[k++] = L'_';
            guion = FALSE;
            out[k++] = c;
        } else if (iswspace(c) || c == L'-' || c == L'_') {
            guion = TRUE;
        }
    }
    out[k] = 0;
    return k >= 2;
}

void FormatoTiempo(DWORD seg, WCHAR *out, size_t cap)
{
    DWORD h = seg / 3600, m = (seg / 60) % 60, s = seg % 60;
    if (h) StringCchPrintfW(out, cap, L"%lu:%02lu:%02lu", h, m, s);
    else   StringCchPrintfW(out, cap, L"%02lu:%02lu", m, s);
}

/* Cambia {0} y {1} por a0 y a1 */
void Formatear(const WCHAR *plantilla, const WCHAR *a0, const WCHAR *a1, WCHAR *out, size_t cap)
{
    size_t k = 0;
    if (!cap) return;
    for (const WCHAR *p = plantilla; *p && k + 1 < cap; p++) {
        if (p[0] == L'{' && (p[1] == L'0' || p[1] == L'1') && p[2] == L'}') {
            const WCHAR *a = p[1] == L'0' ? a0 : a1;
            for (; a && *a && k + 1 < cap; a++) out[k++] = *a;
            p += 2;
        } else {
            out[k++] = *p;
        }
    }
    out[k] = 0;
}

/* Búfer de texto que crece solo */
void T_Agregar(Buf *t, const WCHAR *fmt, ...)
{
    WCHAR linea[2048];
    va_list ap;
    va_start(ap, fmt);
    StringCchVPrintfW(linea, N(linea), fmt, ap);
    va_end(ap);
    size_t len = wcslen(linea);
    if (t->n + len + 1 > t->cap) {
        size_t cap = (t->cap ? t->cap * 2 : 8192) + len;
        WCHAR *s = t->s ? HeapReAlloc(GetProcessHeap(), 0, t->s, cap * sizeof(WCHAR))
                        : HeapAlloc(GetProcessHeap(), 0, cap * sizeof(WCHAR));
        if (!s) return;
        t->s = s;
        t->cap = cap;
    }
    memcpy(t->s + t->n, linea, (len + 1) * sizeof(WCHAR));
    t->n += len;
}

void T_Liberar(Buf *t)
{
    if (t->s) HeapFree(GetProcessHeap(), 0, t->s);
    t->s = NULL;
    t->n = t->cap = 0;
}

/* ================= Rutas ================= */

BOOL Ruta_Unir(WCHAR *out, const WCHAR *carpeta, const WCHAR *nombre)
{
    return SUCCEEDED(StringCchPrintfW(out, RUTA, L"%ls\\%ls", carpeta, nombre)) && wcslen(out) < MAX_PATH - 1;
}

BOOL Ruta_EsCarpeta(const WCHAR *ruta)
{
    DWORD at = GetFileAttributesW(ruta);
    return at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY);
}

BOOL Ruta_EsArchivo(const WCHAR *ruta)
{
    DWORD at = GetFileAttributesW(ruta);
    return at != INVALID_FILE_ATTRIBUTES && !(at & FILE_ATTRIBUTE_DIRECTORY);
}

/* ¿Se puede escribir de verdad? (el acceso controlado de Defender puede dejar crear la carpeta pero no
   escribir en ella). El archivo de prueba se borra solo al cerrarlo. */
BOOL CarpetaEscribible(const WCHAR *carpeta)
{
    WCHAR prueba[RUTA];
    if (!Ruta_Unir(prueba, carpeta, L"prueba_escritura.tmp")) return FALSE;
    HANDLE h = CreateFileW(prueba, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    DWORD escritos = 0;
    BOOL ok = WriteFile(h, "ok", 2, &escritos, NULL) && escritos == 2;
    CloseHandle(h);
    return ok;
}

/* ================= Archivos ================= */

/* Crea un archivo NUEVO (nunca sobrescribe). Si falla a medias, lo borra. */
BOOL Archivo_Escribir(const WCHAR *ruta, const void *datos, DWORD n, DWORD atributos)
{
    DWORD escritos = 0;
    HANDLE h = CreateFileW(ruta, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                           atributos ? atributos : FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = n == 0 || (WriteFile(h, datos, n, &escritos, NULL) && escritos == n);
    CloseHandle(h);
    if (!ok) {
        SetFileAttributesW(ruta, FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(ruta);
    }
    return ok;
}

BOOL Archivo_Leer(const WCHAR *ruta, BYTE **datos, DWORD *n, DWORD maximo)
{
    *datos = NULL;
    *n = 0;
    HANDLE h = CreateFileW(ruta, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    LARGE_INTEGER tam;
    BOOL ok = FALSE;
    if (GetFileSizeEx(h, &tam) && tam.QuadPart <= (LONGLONG)maximo) {
        DWORD t = (DWORD)tam.QuadPart, leidos = 0;
        BYTE *b = HeapAlloc(GetProcessHeap(), 0, t + 2);
        if (b && (t == 0 || (ReadFile(h, b, t, &leidos, NULL) && leidos == t))) {
            b[t] = 0; b[t + 1] = 0;
            *datos = b;
            *n = t;
            ok = TRUE;
        } else if (b) {
            HeapFree(GetProcessHeap(), 0, b);
        }
    }
    CloseHandle(h);
    return ok;
}

int Utf8(const WCHAR *texto, BYTE **out)
{
    *out = NULL;
    int n = WideCharToMultiByte(CP_UTF8, 0, texto, -1, NULL, 0, NULL, NULL);
    if (n <= 0) return -1;
    BYTE *b = HeapAlloc(GetProcessHeap(), 0, (size_t)n);
    if (!b) return -1;
    WideCharToMultiByte(CP_UTF8, 0, texto, -1, (char *)b, n, NULL, NULL);
    *out = b;
    return n - 1;                                         /* sin el nulo final */
}

/* Para los .txt que genera la app: el Bloc de notas muestra bien los acentos con el BOM */
int Utf8ConBom(const WCHAR *texto, BYTE **out)
{
    size_t len = wcslen(texto), extra = 0;
    for (size_t i = 0; i < len; i++) if (texto[i] == L'\n' && (i == 0 || texto[i - 1] != L'\r')) extra++;
    WCHAR *crlf = HeapAlloc(GetProcessHeap(), 0, (len + extra + 1) * sizeof(WCHAR));
    if (!crlf) return -1;
    size_t k = 0;
    for (size_t i = 0; i < len; i++) {
        if (texto[i] == L'\n' && (i == 0 || texto[i - 1] != L'\r')) crlf[k++] = L'\r';
        crlf[k++] = texto[i];
    }
    crlf[k] = 0;
    BYTE *u = NULL;
    int n = Utf8(crlf, &u);
    HeapFree(GetProcessHeap(), 0, crlf);
    if (n < 0) return -1;
    BYTE *b = HeapAlloc(GetProcessHeap(), 0, (size_t)n + 3);
    if (!b) { HeapFree(GetProcessHeap(), 0, u); return -1; }
    b[0] = 0xEF; b[1] = 0xBB; b[2] = 0xBF;
    memcpy(b + 3, u, (size_t)n);
    HeapFree(GetProcessHeap(), 0, u);
    *out = b;
    return n + 3;
}

WCHAR *DesdeUtf8(const BYTE *datos, DWORD n)
{
    if (n >= 3 && datos[0] == 0xEF && datos[1] == 0xBB && datos[2] == 0xBF) { datos += 3; n -= 3; }
    int m = n ? MultiByteToWideChar(CP_UTF8, 0, (const char *)datos, (int)n, NULL, 0) : 0;
    WCHAR *t = HeapAlloc(GetProcessHeap(), 0, ((size_t)m + 1) * sizeof(WCHAR));
    if (!t) return NULL;
    if (m) MultiByteToWideChar(CP_UTF8, 0, (const char *)datos, (int)n, t, m);
    t[m] = 0;
    return t;
}

/* ================= Fechas de archivo ================= */

BOOL PonerFechaFt(const WCHAR *ruta, ULONGLONG ftUtc)
{
    FILETIME ft = { (DWORD)(ftUtc & 0xFFFFFFFFu), (DWORD)(ftUtc >> 32) };
    HANDLE h = CreateFileW(ruta, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = SetFileTime(h, &ft, &ft, &ft);
    CloseHandle(h);
    return ok;
}

/* La fecha se da en hora local (como la muestra el Explorador) */
BOOL PonerFechaLocal(const WCHAR *ruta, const SYSTEMTIME *local)
{
    SYSTEMTIME utc;
    FILETIME ft;
    if (!TzSpecificLocalTimeToSystemTime(NULL, local, &utc) || !SystemTimeToFileTime(&utc, &ft)) return FALSE;
    return PonerFechaFt(ruta, ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime);
}

/* ================= Papelera ================= */

/* Manda un archivo a la Papelera (solo en discos fijos). FALSE si no se pudo o si se borró para siempre. */
BOOL MandarAPapelera(const WCHAR *ruta)
{
#ifdef PRUEBA_SIN_PAPELERA                     /* solo para probar el respaldo del puzzle 14 */
    (void)ruta;
    return FALSE;
#else
    WCHAR desde[RUTA + 2], raiz[RUTA];
    SHQUERYRBINFO antes = { sizeof antes, 0, 0 }, despues = { sizeof despues, 0, 0 };
    ZeroMemory(desde, sizeof desde);
    Cad_Copiar(desde, RUTA, ruta);                         /* doble nulo al final */
    if (!GetVolumePathNameW(ruta, raiz, RUTA) || GetDriveTypeW(raiz) != DRIVE_FIXED) return FALSE;
    BOOL consulta = SUCCEEDED(SHQueryRecycleBinW(raiz, &antes));
    SHFILEOPSTRUCTW op;
    ZeroMemory(&op, sizeof op);
    op.wFunc = FO_DELETE;
    op.pFrom = desde;
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    if (SHFileOperationW(&op) != 0 || op.fAnyOperationsAborted) return FALSE;
    if (GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) return FALSE;
    if (consulta && SUCCEEDED(SHQueryRecycleBinW(raiz, &despues)))
        return despues.i64NumItems > antes.i64NumItems;     /* si no aumentó, se borró para siempre */
    return TRUE;
#endif
}

/* ================= Lienzo BMP ================= */

BOOL Lienzo_Crear(Lienzo *l, int w, int h, COLORREF fondo)
{
    ZeroMemory(l, sizeof *l);
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;                 /* positivo: filas de abajo hacia arriba, como el .bmp */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    l->dc = CreateCompatibleDC(NULL);
    if (!l->dc) return FALSE;
    l->bmp = CreateDIBSection(l->dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!l->bmp || !bits) { DeleteDC(l->dc); l->dc = NULL; return FALSE; }
    l->viejo = SelectObject(l->dc, l->bmp);
    l->bits = (BYTE *)bits;
    l->w = w;
    l->h = h;
    RECT r = { 0, 0, w, h };
    HBRUSH b = CreateSolidBrush(fondo);
    FillRect(l->dc, &r, b);
    DeleteObject(b);
    return TRUE;
}

static HFONT FuenteEvidencia(int px, BOOL sinSuavizado)
{
    static int black = -1;                     /* ¿existe Segoe UI Black? */
    if (black < 0) {
        WCHAR real[LF_FACESIZE] = L"";
        HFONT f = CreateFontW(-20, 0, 0, 0, FW_BLACK, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                              CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI Black");
        HDC dc = GetDC(NULL);
        HGDIOBJ v = SelectObject(dc, f);
        GetTextFaceW(dc, LF_FACESIZE, real);
        SelectObject(dc, v);
        ReleaseDC(NULL, dc);
        DeleteObject(f);
        black = Cad_IgualSinMayus(real, L"Segoe UI Black") ? 1 : 0;
    }
    return CreateFontW(-px, 0, 0, 0, FW_BLACK, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, sinSuavizado ? NONANTIALIASED_QUALITY : ANTIALIASED_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, black ? L"Segoe UI Black" : L"Arial Black");
}

/* Texto negro (o del color dado); en una sola línea baja de 4 en 4 hasta que quepa */
void Lienzo_Texto(Lienzo *l, const WCHAR *t, RECT r, int px, COLORREF c, BOOL sinSuavizado, UINT formato)
{
    HFONT f = NULL;
    for (;;) {
        f = FuenteEvidencia(px, sinSuavizado);
        if (!(formato & DT_SINGLELINE) || px <= 12) break;
        RECT m = { 0, 0, 0, 0 };
        HGDIOBJ v = SelectObject(l->dc, f);
        DrawTextW(l->dc, t, -1, &m, DT_SINGLELINE | DT_CALCRECT | DT_NOPREFIX);
        SelectObject(l->dc, v);
        if (m.right <= r.right - r.left) break;
        DeleteObject(f);
        px -= 4;
    }
    HGDIOBJ v = SelectObject(l->dc, f);
    SetTextColor(l->dc, c);
    SetBkMode(l->dc, TRANSPARENT);
    DrawTextW(l->dc, t, -1, &r, formato | DT_NOPREFIX);
    SelectObject(l->dc, v);
    DeleteObject(f);
}

static HPEN PlumaRedonda(int grosor, COLORREF c)
{
    LOGBRUSH lb = { BS_SOLID, c, 0 };
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND, (DWORD)grosor, &lb, 0, NULL);
}

void Lienzo_Trazo(Lienzo *l, const POINT *p, int n, int grosor, COLORREF c)
{
    HPEN pen = PlumaRedonda(grosor, c);
    HGDIOBJ v = SelectObject(l->dc, pen);
    Polyline(l->dc, p, n);
    SelectObject(l->dc, v);
    DeleteObject(pen);
}

void Lienzo_Elipse(Lienzo *l, int cx, int cy, int r, int grosor, COLORREF c)
{
    HPEN pen = PlumaRedonda(grosor, c);
    HGDIOBJ vp = SelectObject(l->dc, pen), vb = SelectObject(l->dc, GetStockObject(NULL_BRUSH));
    Ellipse(l->dc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(l->dc, vp);
    SelectObject(l->dc, vb);
    DeleteObject(pen);
}

/* BITMAPFILEHEADER + BITMAPINFOHEADER + píxeles (las filas de un DIB ya vienen alineadas a 4 bytes) */
int Lienzo_Bytes(Lienzo *l, BYTE **out)
{
    *out = NULL;
    GdiFlush();
    DWORD fila = (DWORD)((l->w * 3 + 3) & ~3), pix = fila * (DWORD)l->h;
    DWORD cab = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER), total = cab + pix;
    BYTE *b = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, total);
    if (!b) return -1;
    BITMAPFILEHEADER bf;
    BITMAPINFOHEADER bi;
    ZeroMemory(&bf, sizeof bf);
    ZeroMemory(&bi, sizeof bi);
    bf.bfType = 0x4D42;                        /* "BM" */
    bf.bfSize = total;
    bf.bfOffBits = cab;
    bi.biSize = sizeof bi;
    bi.biWidth = l->w;
    bi.biHeight = l->h;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = pix;
    bi.biXPelsPerMeter = bi.biYPelsPerMeter = 3780;   /* 96 ppp */
    memcpy(b, &bf, sizeof bf);
    memcpy(b + sizeof bf, &bi, sizeof bi);
    memcpy(b + cab, l->bits, pix);
    *out = b;
    return (int)total;
}

void Lienzo_Liberar(Lienzo *l)
{
    if (l->dc) {
        SelectObject(l->dc, l->viejo);
        DeleteDC(l->dc);
    }
    if (l->bmp) DeleteObject(l->bmp);
    ZeroMemory(l, sizeof *l);
}

/* Ruta real (SHGetKnownFolderPath) y nombre que muestra el Explorador ("Documentos") */
BOOL Ruta_Conocida(const KNOWNFOLDERID *id, WCHAR *ruta, WCHAR *mostrar)
{
    PWSTR p = NULL;
    BOOL ok = FALSE;
    ruta[0] = 0;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, NULL, &p)) && p) {
        if (wcslen(p) < MAX_PATH - 120) {
            Cad_Copiar(ruta, RUTA, p);
            DWORD at = GetFileAttributesW(ruta);
            ok = (at != INVALID_FILE_ATTRIBUTES) && (at & FILE_ATTRIBUTE_DIRECTORY);
        }
        CoTaskMemFree(p);
    }
    if (mostrar) {
        const WCHAR *ultimo = wcsrchr(ruta, L'\\');
        Cad_Copiar(mostrar, 64, ultimo ? ultimo + 1 : ruta);
        IShellItem *item = NULL;
        if (SUCCEEDED(SHGetKnownFolderItem(id, KF_FLAG_DEFAULT, NULL, &IID_IShellItem, (void **)&item))) {
            PWSTR nom = NULL;
            if (SUCCEEDED(IShellItem_GetDisplayName(item, SIGDN_NORMALDISPLAY, &nom)) && nom) {
                if (nom[0] && wcslen(nom) < 60 && !wcschr(nom, L'*')) Cad_Copiar(mostrar, 64, nom);
                CoTaskMemFree(nom);
            }
            IShellItem_Release(item);
        }
    }
    return ok;
}

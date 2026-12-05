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

/* ================= Rutas ================= */

BOOL Ruta_Unir(WCHAR *out, const WCHAR *carpeta, const WCHAR *nombre)
{
    return SUCCEEDED(StringCchPrintfW(out, RUTA, L"%ls\\%ls", carpeta, nombre)) && wcslen(out) < MAX_PATH - 1;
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

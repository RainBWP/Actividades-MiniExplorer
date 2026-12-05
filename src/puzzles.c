/* puzzles.c - Generación y validación de cada puzzle, y textos de la tabla */
#include "app.h"
#define CONTENIDO_TABLAS
#include "contenido.h"

static BOOL Valido(int id) { return id >= 1 && id <= NUM_RETOS; }

const WCHAR *Puzzle_Titulo(int id) { return Valido(id) ? k_puz[id].titulo : L""; }
WCHAR        Puzzle_Letra(int id)  { return Valido(id) ? k_puz[id].letra : 0; }
const WCHAR *Puzzle_Sabias(int id) { return Valido(id) ? k_puz[id].sabias : NULL; }
BOOL         Puzzle_TieneClave(int id) { return id != 11; }

int Puzzle_Acto(int id)
{
    if (id >= 1 && id <= 5) return 1;
    if (id >= 6 && id <= 11) return 2;
    if (id >= 12 && id <= 15) return 3;
    if (id == 16 || id == PUZ_META) return 4;
    return 0;
}

void Puzzle_Kicker(int id, WCHAR *out, size_t cap)
{
    int acto = Puzzle_Acto(id);
    if (id == PUZ_META)        StringCchCopyW(out, cap, L"final \x00B7 frase final");
    else if (acto == 4)        StringCchPrintfW(out, cap, L"final \x00B7 puzzle %d de %d", id, NUM_PUZZLES);
    else if (acto > 0)         StringCchPrintfW(out, cap, L"acto %d \x00B7 puzzle %d de %d", acto, id, NUM_PUZZLES);
    else                       StringCchPrintfW(out, cap, L"bonus \x00B7 b%d de %d", id - PUZ_B1 + 1, NUM_BONUS);
}

/* Instrucción y pistas con los nombres reales del puzzle (el 14 cambia si no hay Papelera) */
void Puzzle_ArmarTextos(int id)
{
    if (!Valido(id)) { g.instr[0] = g.pistaTxt[0][0] = g.pistaTxt[1][0] = 0; return; }
    const WCHAR *a0 = g.d.nom[id][0], *a1 = g.d.nom[id][1];
    BOOL alterno = (id == 14 && g.d.p14modo == 2);
    Formatear(alterno ? k_instr14b : k_puz[id].instr, a0, a1, g.instr, N(g.instr));
    for (int i = 0; i < 2; i++)
        Formatear(alterno ? k_pistas14b[i] : k_puz[id].pista[i], a0, a1, g.pistaTxt[i], N(g.pistaTxt[i]));
}

/* ================= Datos aleatorios de la partida ================= */

void Juego_NuevosDatos(Juego *j)
{
    Datos *d = &j->d;
    ZeroMemory(d, sizeof *d);
    StringCchPrintfW(d->hex, N(d->hex), L"%04x", Azar(0x10000));

    /* Meta: las 16 letras revueltas (nunca en el orden original) */
    static const WCHAR frase[] = L"DETECTIVEDIGITAL";
    do {
        int orden[16];
        for (int i = 0; i < 16; i++) orden[i] = i;
        Barajar(orden, 16);
        for (int i = 0; i < 16; i++) d->meta[i] = frase[orden[i]];
        d->meta[16] = 0;
    } while (!wcscmp(d->meta, frase));

    /* Puzzle 8: sufijos hex distintos y fechas que suben de 1 a 3 días, a una hora entre 8 y 20 */
    for (int i = 0; i < 8; i++) {
        BOOL repetido;
        do {
            StringCchPrintfW(d->p8suf[i], 4, L"%03x", Azar(0x1000));
            repetido = FALSE;
            for (int k = 0; k < i; k++) if (!wcscmp(d->p8suf[k], d->p8suf[i])) repetido = TRUE;
        } while (repetido);
    }
    FILETIME ahora;
    GetSystemTimeAsFileTime(&ahora);
    const ULONGLONG hora = 3600ULL * 10000000ULL, dia = 24 * hora;
    ULONGLONG base = (((ULONGLONG)ahora.dwHighDateTime << 32) | ahora.dwLowDateTime) - 30 * dia;
    base -= base % dia;                                     /* medianoche (UTC) de hace 30 días */
    int dias = 0;
    for (int i = 0; i < 8; i++) {
        dias += AzarRango(1, 3);
        d->p8ft[i] = base + (ULONGLONG)dias * dia + (ULONGLONG)AzarRango(8, 20) * hora +
                     (ULONGLONG)AzarRango(0, 59) * (hora / 60);
    }

    /* Puzzle 11: qué número lleva cada foto de nombre feo */
    for (int i = 0; i < 5; i++) d->p11num[i] = i + 1;
    Barajar(d->p11num, 5);

    /* Puzzle 16: el más pesado entre 36 y 40 KB; los demás distintos, de 1 a 32 KB, separados */
    d->p16mayor = AzarRango(0, 9);
    int casillas[16];
    for (int i = 0; i < 16; i++) casillas[i] = i;
    Barajar(casillas, 16);
    for (int i = 0, k = 0; i < 10; i++) {
        if (i == d->p16mayor) d->p16tam[i] = AzarRango(36864, 40960);
        else d->p16tam[i] = 1024 + casillas[k++] * 2048 + AzarRango(0, 511);
    }

    /* Bonus 3: tamaños exactos */
    for (int i = 0; i < 3; i++) d->b3tam[i] = AzarRango(1000, 5000);
}

/* ================= Crear archivos y carpetas (solo CREATE_NEW, todo al manifiesto) ================= */

/* "nombre.ext" -> "nombre_2.ext" (k >= 2) */
static void NombreAlterno(const WCHAR *base, int k, WCHAR *out, size_t cap)
{
    if (k < 2) { Cad_Copiar(out, cap, base); return; }
    const WCHAR *punto = wcsrchr(base, L'.');
    if (!punto || punto == base) { StringCchPrintfW(out, cap, L"%ls_%d", base, k); return; }
    StringCchPrintfW(out, cap, L"%.*ls_%d%ls", (int)(punto - base), base, k, punto);
}

static BOOL EscribirNuevo(const WCHAR *ruta, const BYTE *d, DWORD n, DWORD atrib, WCHAR tipo)
{
    BYTE dig[16];
    WCHAR hex[33];
    if (!Archivo_Escribir(ruta, d, n, atrib)) return FALSE;
    if (!Md5Bytes(d, n, dig)) hex[0] = 0;
    else Md5Hex(dig, hex);
    Manifiesto_Agregar(tipo, hex, ruta);
    return TRUE;
}

/* Crea carpeta\base (o base_2...) si falta. El nombre usado queda en g.d.nom[id][k]. Si ya existe uno
   de la app (también renombrado en la misma carpeta, por md5), no hace nada. */
static BOOL CrearArchivo(int id, int k, const WCHAR *carpeta, const WCHAR *base, const BYTE *d, DWORD n,
                         DWORD atrib, WCHAR tipo)
{
    WCHAR *nom = g.d.nom[id][k], ruta[RUTA], cand[NOM_LEN];
    if (nom[0]) {
        if (!Ruta_Unir(ruta, carpeta, nom)) return FALSE;
        if (Presente(ruta)) return TRUE;
        if (EscribirNuevo(ruta, d, n, atrib, tipo)) return TRUE;
    }
    for (int i = 1; i <= 9; i++) {
        NombreAlterno(base, i, cand, N(cand));
        if (!Ruta_Unir(ruta, carpeta, cand)) return FALSE;
        if (GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) {
            if (Ruta_EsArchivo(ruta) && Manifiesto_Contiene(ruta)) { Cad_Copiar(nom, NOM_LEN, cand); return TRUE; }
            continue;                                   /* ocupado por algo que no es de la app */
        }
        if (EscribirNuevo(ruta, d, n, atrib, tipo)) { Cad_Copiar(nom, NOM_LEN, cand); return TRUE; }
        return FALSE;
    }
    return FALSE;
}

/* Igual para carpetas; deja la ruta completa en rutaOut */
static BOOL CrearCarpeta(int id, int k, const WCHAR *padre, const WCHAR *base, DWORD atrib, WCHAR *rutaOut)
{
    WCHAR *nom = g.d.nom[id][k], cand[NOM_LEN];
    if (nom[0] && Ruta_Unir(rutaOut, padre, nom)) {
        if (Ruta_EsCarpeta(rutaOut)) return TRUE;
        if (CreateDirectoryW(rutaOut, NULL)) {
            if (atrib) SetFileAttributesW(rutaOut, atrib);
            if (!Manifiesto_Contiene(rutaOut)) Manifiesto_Agregar(L'C', NULL, rutaOut);
            return TRUE;
        }
    }
    for (int i = 1; i <= 9; i++) {
        NombreAlterno(base, i, cand, N(cand));
        if (!Ruta_Unir(rutaOut, padre, cand)) return FALSE;
        if (GetFileAttributesW(rutaOut) != INVALID_FILE_ATTRIBUTES) {
            if (Ruta_EsCarpeta(rutaOut) && Manifiesto_Contiene(rutaOut)) { Cad_Copiar(nom, NOM_LEN, cand); return TRUE; }
            continue;
        }
        if (!CreateDirectoryW(rutaOut, NULL)) return FALSE;
        if (atrib) SetFileAttributesW(rutaOut, atrib);
        Manifiesto_Agregar(L'C', NULL, rutaOut);
        Cad_Copiar(nom, NOM_LEN, cand);
        return TRUE;
    }
    return FALSE;
}

/* Texto de archivo: UTF-8 con BOM y CRLF */
static BOOL CrearTexto(int id, int k, const WCHAR *carpeta, const WCHAR *base, const WCHAR *texto, DWORD atrib)
{
    BYTE *u = NULL;
    int n = Utf8ConBom(texto, &u);
    if (n < 0) return FALSE;
    BOOL ok = CrearArchivo(id, k, carpeta, base, u, (DWORD)n, atrib, L'A');
    HeapFree(GetProcessHeap(), 0, u);
    return ok;
}

#define AL_AZAR(lista) (lista)[Azar((UINT)N(lista))]

/* ================= Acto 1 ================= */

static BOOL Gen01(void)
{
    Buf t = { NULL, 0, 0 };
    T_Agregar(&t, BIT_TITULO);
    int min = 8 * 60;
    for (int i = 0; i < 1998; i++) {
        min += AzarRango(3, 17);
        T_Agregar(&t, BIT_LINEA, min / 1440 + 1, (min / 60) % 24, min % 60, AL_AZAR(k_bitSujeto),
                  AL_AZAR(k_bitAccion), AL_AZAR(k_bitLugar), AL_AZAR(k_bitFinal));
    }
    T_Agregar(&t, BIT_CLAVE);
    BOOL ok = t.s && CrearTexto(1, 0, g.caso, L"bitacora.txt", t.s, 0);
    T_Liberar(&t);
    return ok;
}

static BOOL Gen02(void)
{
    WCHAR espacios[401];
    for (int i = 0; i < 400; i++) espacios[i] = L' ';
    espacios[400] = 0;
    Buf t = { NULL, 0, 0 };
    T_Agregar(&t, L"%ls%ls%ls", NOTA_LARGA_1, espacios, NOTA_LARGA_2);
    BOOL ok = t.s && CrearTexto(2, 0, g.caso, L"nota_larga.txt", t.s, 0);
    T_Liberar(&t);
    return ok;
}

static BOOL Gen03(void)
{
    WCHAR priv[RUTA];
    if (!CrearCarpeta(3, 0, g.caso, L"Privado", FILE_ATTRIBUTE_HIDDEN, priv)) return FALSE;
    return CrearTexto(3, 1, priv, L"clave.txt", PRIVADO_CLAVE, 0);
}

/* Cuántas veces aparece 'aguja' (sin distinguir mayúsculas) */
static int Contar(const WCHAR *texto, const WCHAR *aguja)
{
    int n = 0, la = (int)wcslen(aguja), lt = (int)wcslen(texto);
    for (int i = 0; i + la <= lt; i++)
        if (CompareStringOrdinal(texto + i, la, aguja, la, TRUE) == CSTR_EQUAL) n++;
    return n;
}

static BOOL Gen04(void)
{
    for (int intento = 0; intento < 10; intento++) {
        /* Líneas 20..140 al azar para los 3 señuelos y la clave, todas distintas */
        int lin[4];
        for (int i = 0; i < 4; i++) {
            BOOL rep;
            do {
                lin[i] = AzarRango(20, 140);
                rep = FALSE;
                for (int k = 0; k < i; k++) if (lin[k] == lin[i]) rep = TRUE;
            } while (rep);
        }
        Buf t = { NULL, 0, 0 };
        T_Agregar(&t, EXP_TITULO);
        int seccion = 1;
        for (int l = 1; l <= 150; l++) {
            if (l % 15 == 1) T_Agregar(&t, EXP_SECCION, seccion++);
            BOOL especial = FALSE;
            for (int i = 0; i < 4; i++) {
                if (lin[i] != l) continue;
                T_Agregar(&t, L"%ls", i < 3 ? k_expSenuelo[i] : EXP_CLAVE);
                especial = TRUE;
            }
            if (!especial)
                T_Agregar(&t, EXP_LINEA, AL_AZAR(k_expSujeto), AL_AZAR(k_expVerbo), AL_AZAR(k_expCosa));
        }
        BOOL bien = t.s && Contar(t.s, EXP_BUSCAR) == 1;
        BOOL ok = bien && CrearTexto(4, 0, g.caso, L"expediente.txt", t.s, 0);
        T_Liberar(&t);
        if (bien) return ok;
    }
    return FALSE;
}

/* ================= Preparar y comprobar ================= */

static void NombreEquipo(WCHAR *out, size_t cap)
{
    WCHAR buf[256];
    DWORD n = N(buf);
    out[0] = 0;
    if (GetComputerNameExW(ComputerNameDnsHostname, buf, &n) && buf[0]) { Cad_Copiar(out, cap, buf); return; }
    n = N(buf);
    if (GetComputerNameExW(ComputerNameNetBIOS, buf, &n)) Cad_Copiar(out, cap, buf);
}

static DWORD Procesadores(void)
{
    DWORD n = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if (!n) {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        n = si.dwNumberOfProcessors;
    }
    return n;
}

void Puzzle_ClaveMostrable(int id, WCHAR *out, size_t cap)
{
    out[0] = 0;
    if (!Valido(id)) return;
    if (id == 5) NombreEquipo(out, cap);
    else if (id == PUZ_B1 + 2) StringCchPrintfW(out, cap, L"%d", g.d.b3tam[0] + g.d.b3tam[1] + g.d.b3tam[2]);
    else if (id == PUZ_B1 + 3) StringCchPrintfW(out, cap, L"%lu", Procesadores());
    else if (k_puz[id].clave) Cad_Copiar(out, cap, k_puz[id].clave);
}

/* Crea (solo si faltan) los archivos del puzzle y deja listos g.instr, g.pistaTxt y g.clave */
BOOL Puzzle_Preparar(int id)
{
    if (!Valido(id)) return FALSE;
    BOOL ok = TRUE;
    if (id != 5 && id != 13 && id != PUZ_META && id != PUZ_B1 + 3 && !Ruta_EsCarpeta(g.caso)) ok = Caso_Asegurar(&g);
    if (ok) {
        switch (id) {
        case 1: ok = Gen01(); break;
        case 2: ok = Gen02(); break;
        case 3: ok = Gen03(); break;
        case 4: ok = Gen04(); break;
        default: break;
        }
    }
    WCHAR original[128];
    Puzzle_ClaveMostrable(id, original, N(original));
    NormalizarClave(original, g.clave, N(g.clave));
    Puzzle_ArmarTextos(id);
    return ok;
}

/* Normaliza lo que escribió el alumno; en contraseñas numéricas también ignora comas y puntos */
BOOL Puzzle_Comprobar(const WCHAR *texto)
{
    WCHAR norm[128];
    if (!g.clave[0]) return FALSE;
    NormalizarClave(texto, norm, N(norm));
    if (EsNumero(g.clave)) {
        WCHAR *w = norm;
        for (const WCHAR *r = norm; *r; r++) if (*r != L',' && *r != L'.') *w++ = *r;
        *w = 0;
    }
    return wcscmp(norm, g.clave) == 0;
}

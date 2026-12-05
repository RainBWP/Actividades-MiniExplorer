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
    WCHAR original[128];
    Puzzle_ClaveMostrable(id, original, N(original));
    NormalizarClave(original, g.clave, N(g.clave));
    Puzzle_ArmarTextos(id);
    return TRUE;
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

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
    TIME_ZONE_INFORMATION tz;
    if (GetTimeZoneInformation(&tz) != TIME_ZONE_ID_INVALID)  /* medianoche local: UTC = local + Bias */
        base = (ULONGLONG)((LONGLONG)base + (LONGLONG)tz.Bias * 60 * 10000000LL);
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

static BOOL s_creado;                      /* TRUE si la última llamada creó un archivo nuevo */

static BOOL EscribirNuevo(const WCHAR *ruta, const BYTE *d, DWORD n, DWORD atrib, WCHAR tipo)
{
    BYTE dig[16];
    WCHAR hex[33];
    if (!Archivo_Escribir(ruta, d, n, atrib)) return FALSE;
    s_creado = TRUE;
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

/* Texto de archivo: UTF-8 con BOM y CRLF ('P' en el manifiesto si va a la Papelera) */
static BOOL CrearTextoTipo(int id, int k, const WCHAR *carpeta, const WCHAR *base, const WCHAR *texto, DWORD atrib,
                           WCHAR tipo)
{
    BYTE *u = NULL;
    int n = Utf8ConBom(texto, &u);
    if (n < 0) return FALSE;
    BOOL ok = CrearArchivo(id, k, carpeta, base, u, (DWORD)n, atrib, tipo);
    HeapFree(GetProcessHeap(), 0, u);
    return ok;
}

static BOOL CrearTexto(int id, int k, const WCHAR *carpeta, const WCHAR *base, const WCHAR *texto, DWORD atrib)
{
    return CrearTextoTipo(id, k, carpeta, base, texto, atrib, L'A');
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

/* ================= Acto 2 ================= */

/* Imagen con una palabra grande, negra sobre blanco */
static BOOL CrearImagenTexto(int id, int k, const WCHAR *carpeta, const WCHAR *base, int w, int h,
                             const WCHAR *texto, int px)
{
    Lienzo l;
    BYTE *b = NULL;
    if (!Lienzo_Crear(&l, w, h, EVID_BLANCO)) return FALSE;
    RECT r = { 20, 0, w - 20, h };
    Lienzo_Texto(&l, texto, r, px, EVID_NEGRO, FALSE, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    int n = Lienzo_Bytes(&l, &b);
    Lienzo_Liberar(&l);
    if (n < 0) return FALSE;
    BOOL ok = CrearArchivo(id, k, carpeta, base, b, (DWORD)n, 0, L'A');
    HeapFree(GetProcessHeap(), 0, b);
    return ok;
}

static BOOL Gen06(void)
{
    return CrearImagenTexto(6, 0, g.caso, L"evidencia.dat", 600, 200, P6_TEXTO, 120);
}

static BOOL Gen07(void)
{
    s_creado = FALSE;
    if (!CrearTexto(7, 0, g.caso, L"carta_antigua.txt", CARTA_TEXTO, 0)) return FALSE;
    if (!s_creado) return TRUE;                 /* ya existía: no se le cambia la fecha */
    WCHAR ruta[RUTA];
    SYSTEMTIME f = { 1998, 8, 0, 12, 10, 30, 0, 0 };
    return Ruta_Unir(ruta, g.caso, g.d.nom[7][0]) && PonerFechaLocal(ruta, &f);
}

static BOOL Gen08(void)
{
    WCHAR dir[RUTA];
    if (!CrearCarpeta(8, 0, g.caso, L"Recuerdos", 0, dir)) return FALSE;
    for (int i = 0; i < 8; i++) {
        WCHAR nombre[16], ruta[RUTA];
        StringCchPrintfW(nombre, N(nombre), L"%lc-%ls.txt", k_p8letras[i], g.d.p8suf[i]);
        if (!Ruta_Unir(ruta, dir, nombre)) return FALSE;
        if (Presente(ruta) || GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) continue;
        BYTE *u = NULL;
        int n = Utf8ConBom(k_p8texto[i], &u);
        if (n < 0) return FALSE;
        BOOL ok = EscribirNuevo(ruta, u, (DWORD)n, 0, L'A');
        HeapFree(GetProcessHeap(), 0, u);
        if (!ok || !PonerFechaFt(ruta, g.d.p8ft[i])) return FALSE;
    }
    return TRUE;
}

static BOOL Gen09(void) { return CrearTexto(9, 0, g.caso, L"codigo.txt", CODIGO_TEXTO, 0); }
static BOOL Gen10(void) { return CrearTexto(10, 0, g.caso, L"mensaje.txt", RUIDO_TEXTO, 0); }

/* Foto del puzzle 11: el número grande a la izquierda y un dibujo a la derecha */
static int Foto11(int num, BYTE **out)
{
    Lienzo l;
    *out = NULL;
    if (!Lienzo_Crear(&l, 400, 300, EVID_BLANCO)) return -1;
    WCHAR t[4];
    StringCchPrintfW(t, N(t), L"%d", num);
    RECT r = { 10, 30, 180, 270 };
    Lienzo_Texto(&l, t, r, 170, EVID_NEGRO, FALSE, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    const int G = 8;
    switch (num) {
    case 1: {                                   /* sol */
        Lienzo_Elipse(&l, 290, 150, 45, G, EVID_NEGRO);
        static const int dx[8] = { 0, 50, 70, 50, 0, -50, -70, -50 }, dy[8] = { -70, -50, 0, 50, 70, 50, 0, -50 };
        for (int i = 0; i < 8; i++) {
            POINT p[2] = { { 290 + dx[i] * 85 / 100, 150 + dy[i] * 85 / 100 }, { 290 + dx[i] * 115 / 100, 150 + dy[i] * 115 / 100 } };
            Lienzo_Trazo(&l, p, 2, G, EVID_NEGRO);
        }
        break;
    }
    case 2: {                                   /* montañas */
        POINT p[6] = { { 200, 240 }, { 260, 110 }, { 300, 170 }, { 340, 90 }, { 390, 240 }, { 200, 240 } };
        Lienzo_Trazo(&l, p, 6, G, EVID_NEGRO);
        break;
    }
    case 3: {                                   /* casa */
        POINT cuerpo[5] = { { 220, 140 }, { 360, 140 }, { 360, 240 }, { 220, 240 }, { 220, 140 } };
        POINT techo[3] = { { 205, 145 }, { 290, 70 }, { 375, 145 } };
        POINT puerta[4] = { { 275, 240 }, { 275, 190 }, { 305, 190 }, { 305, 240 } };
        Lienzo_Trazo(&l, cuerpo, 5, G, EVID_NEGRO);
        Lienzo_Trazo(&l, techo, 3, G, EVID_NEGRO);
        Lienzo_Trazo(&l, puerta, 4, G, EVID_NEGRO);
        break;
    }
    case 4: {                                   /* árbol */
        POINT tronco[4] = { { 280, 250 }, { 280, 180 }, { 300, 180 }, { 300, 250 } };
        Lienzo_Trazo(&l, tronco, 4, G, EVID_NEGRO);
        Lienzo_Elipse(&l, 290, 125, 58, G, EVID_NEGRO);
        break;
    }
    default: {                                  /* barco */
        POINT casco[5] = { { 200, 190 }, { 380, 190 }, { 350, 240 }, { 230, 240 }, { 200, 190 } };
        POINT mastil[2] = { { 290, 190 }, { 290, 70 } };
        POINT vela[4] = { { 300, 80 }, { 300, 175 }, { 370, 175 }, { 300, 80 } };
        Lienzo_Trazo(&l, casco, 5, G, EVID_NEGRO);
        Lienzo_Trazo(&l, mastil, 2, G, EVID_NEGRO);
        Lienzo_Trazo(&l, vela, 4, G, EVID_NEGRO);
        break;
    }
    }
    int n = Lienzo_Bytes(&l, out);
    Lienzo_Liberar(&l);
    return n;
}

static BOOL Gen11(void)
{
    WCHAR dir[RUTA];
    if (!CrearCarpeta(11, 0, g.caso, L"Fotos_Viaje", 0, dir)) return FALSE;
    for (int k = 0; k < 5; k++) {
        int num = g.d.p11num[k];
        BYTE *b = NULL, dig[16];
        int n = Foto11(num, &b);
        if (n < 0) return FALSE;
        WCHAR *md5 = g.d.p11md5[num - 1], encontrada[RUTA];
        BOOL ok = Md5Bytes(b, (DWORD)n, dig);
        if (ok) Md5Hex(dig, md5);
        if (ok && !Carpeta_BuscarMd5(dir, md5, encontrada)) {   /* esa foto no está (ni renombrada) */
            ok = FALSE;
            for (int i = 1; i <= 9 && !ok; i++) {
                WCHAR nombre[NOM_LEN], ruta[RUTA];
                NombreAlterno(k_p11nombre[k], i, nombre, N(nombre));
                if (!Ruta_Unir(ruta, dir, nombre)) break;
                if (GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) continue;
                ok = EscribirNuevo(ruta, b, (DWORD)n, 0, L'A');
                if (!ok) break;
            }
        }
        HeapFree(GetProcessHeap(), 0, b);
        if (!ok) return FALSE;
    }
    return TRUE;
}

/* "revisar" del puzzle 11: las 5 fotos con su nombre correcto y nada más. Escribe el primer problema. */
BOOL Puzzle_Revisar11(WCHAR *msg, size_t cap)
{
    WCHAR dir[RUTA], nombre[NOM_LEN], ruta[RUTA], doble[RUTA], hex[33];
    if (!Ruta_Unir(dir, g.caso, g.d.nom[11][0]) || !Ruta_EsCarpeta(dir)) {
        StringCchPrintfW(msg, cap, T_P11_SIN_CARPETA, g.d.nom[11][0]);
        return FALSE;
    }
    for (int n = 1; n <= 5; n++) {
        StringCchPrintfW(nombre, N(nombre), P11_DESTINO, n);
        if (!Ruta_Unir(ruta, dir, nombre)) return FALSE;
        if (!Ruta_EsArchivo(ruta)) {
            StringCchPrintfW(doble, N(doble), L"%ls.bmp", ruta);
            if (Ruta_EsArchivo(doble)) StringCchPrintfW(msg, cap, T_P11_DOBLE, nombre);
            else StringCchPrintfW(msg, cap, T_P11_FALTA, nombre);
            return FALSE;
        }
        if (!Md5Archivo(ruta, hex) || wcscmp(hex, g.d.p11md5[n - 1])) {
            StringCchPrintfW(msg, cap, T_P11_MAL, nombre);
            return FALSE;
        }
    }
    /* ¿Sobran fotos? (.bmp que no son Viaje_01..05) */
    WCHAR patron[RUTA];
    int bmps = 0;
    WIN32_FIND_DATAW fd;
    if (Ruta_Unir(patron, dir, L"*")) {
        HANDLE f = FindFirstFileW(patron, &fd);
        if (f != INVALID_HANDLE_VALUE) {
            do {
                size_t l = wcslen(fd.cFileName);
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && l > 4 &&
                    Cad_IgualSinMayus(fd.cFileName + l - 4, L".bmp")) bmps++;
            } while (FindNextFileW(f, &fd));
            FindClose(f);
        }
    }
    if (bmps > 5) {
        StringCchPrintfW(msg, cap, T_P11_SOBRAN, g.d.nom[11][0]);
        return FALSE;
    }
    return TRUE;
}

/* Para el maestro: qué nombre feo corresponde a cada Viaje_0n.bmp */
void Puzzle_Mapeo11(WCHAR *out, size_t cap)
{
    out[0] = 0;
    for (int k = 0; k < 5; k++) {
        WCHAR linea[96];
        StringCchPrintfW(linea, N(linea), L"%ls%ls \x2192 " P11_DESTINO, k ? L"\n" : L"", k_p11nombre[k], g.d.p11num[k]);
        StringCchCatW(out, cap, linea);
    }
}

/* ================= Acto 3 ================= */

/* Letras casi blancas sobre blanco y sin suavizado: la imagen tiene exactamente 2 colores */
static BOOL Gen12(void)
{
    Lienzo l;
    BYTE *b = NULL;
    if (!Lienzo_Crear(&l, 800, 300, EVID_BLANCO)) return FALSE;
    RECT r = { 40, 0, 760, 300 };
    Lienzo_Texto(&l, P12_TEXTO, r, 150, EVID_FANTASMA, TRUE, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    int n = Lienzo_Bytes(&l, &b);
    Lienzo_Liberar(&l);
    if (n < 0) return FALSE;
    BOOL ok = CrearArchivo(12, 0, g.caso, L"blanco.bmp", b, (DWORD)n, 0, L'A');
    HeapFree(GetProcessHeap(), 0, b);
    return ok;
}

/* Respaldo del 14 cuando no hay Papelera: rescate.txt oculto dentro de Respaldo */
static BOOL Gen14Respaldo(void)
{
    WCHAR dir[RUTA];
    if (!CrearCarpeta(14, 1, g.caso, L"Respaldo", 0, dir)) return FALSE;
    if (!CrearTexto(14, 0, dir, L"rescate.txt", RESCATE_TEXTO, FILE_ATTRIBUTE_HIDDEN)) return FALSE;
    g.d.p14modo = 2;
    return TRUE;
}

static BOOL Gen14(void)
{
    if (g.d.p14modo == 1) return TRUE;          /* sigue en la Papelera (o ya lo restauraron) */
    if (g.d.p14modo == 2) return Gen14Respaldo();
    WCHAR ruta[RUTA];
    if (!CrearTextoTipo(14, 0, g.caso, L"rescate.txt", RESCATE_TEXTO, 0, L'P')) return FALSE;
    if (!Ruta_Unir(ruta, g.caso, g.d.nom[14][0])) return FALSE;
    if (MandarAPapelera(ruta)) { g.d.p14modo = 1; return TRUE; }
    /* Sin Papelera: el archivo de la app que haya quedado se quita y se usa el respaldo */
    if (Ruta_EsArchivo(ruta)) DeleteFileW(ruta);
    g.d.nom[14][0][0] = 0;
    return Gen14Respaldo();
}

static BOOL Gen15(void)
{
    s_creado = FALSE;
    if (!CrearTexto(15, 0, g.caso, L"diario.txt", DIARIO_TEXTO, 0)) return FALSE;
    if (!s_creado) return TRUE;
    WCHAR ruta[RUTA];
    SYSTEMTIME f = { 2019, 3, 0, 14, 18, 45, 0, 0 };
    return Ruta_Unir(ruta, g.caso, g.d.nom[15][0]) && PonerFechaLocal(ruta, &f);
}

/* ================= Final ================= */

/* Archivo de texto de tamaño exacto (BOM incluido): una línea + relleno ASCII */
static BOOL TextoDeTamano(const WCHAR *ruta, int tam, const WCHAR *linea, const char *relleno)
{
    BYTE *u = NULL;
    int n = Utf8ConBom(linea, &u);
    if (n < 0 || n > tam) { if (u) HeapFree(GetProcessHeap(), 0, u); return FALSE; }
    BYTE *b = HeapAlloc(GetProcessHeap(), 0, (size_t)tam);
    if (!b) { HeapFree(GetProcessHeap(), 0, u); return FALSE; }
    memcpy(b, u, (size_t)n);
    HeapFree(GetProcessHeap(), 0, u);
    int largo = (int)strlen(relleno);
    for (int i = n, k = 0; i < tam; i++, k++) b[i] = (BYTE)relleno[k % largo];
    BOOL ok = EscribirNuevo(ruta, b, (DWORD)tam, 0, L'A');
    HeapFree(GetProcessHeap(), 0, b);
    return ok;
}

static BOOL Registro16(const WCHAR *ruta, int tam, const WCHAR *bits)
{
    WCHAR linea[48];
    StringCchPrintfW(linea, N(linea), P16_CODIGO, bits);
    return TextoDeTamano(ruta, tam, linea, P16_RELLENO);
}

static BOOL Gen16(void)
{
    /* Imagen con dos líneas, guardada como .dat */
    Lienzo l;
    BYTE *b = NULL;
    if (!Lienzo_Crear(&l, 900, 300, EVID_BLANCO)) return FALSE;
    RECT r1 = { 30, 40, 870, 150 }, r2 = { 30, 150, 870, 260 };
    Lienzo_Texto(&l, P16_LINEA1, r1, 72, EVID_NEGRO, FALSE, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    Lienzo_Texto(&l, P16_LINEA2, r2, 72, EVID_NEGRO, FALSE, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    int n = Lienzo_Bytes(&l, &b);
    Lienzo_Liberar(&l);
    if (n < 0) return FALSE;
    BOOL ok = CrearArchivo(16, 0, g.caso, L"evidencia_final.dat", b, (DWORD)n, 0, L'A');
    HeapFree(GetProcessHeap(), 0, b);
    if (!ok) return FALSE;

    /* Boveda oculta con 10 registros; el más pesado tiene 01100100 (100) */
    WCHAR dir[RUTA];
    if (!CrearCarpeta(16, 1, g.caso, L"Boveda", FILE_ATTRIBUTE_HIDDEN, dir)) return FALSE;
    for (int i = 0; i < 10; i++) {
        WCHAR nombre[24], ruta[RUTA], bits[9];
        StringCchPrintfW(nombre, N(nombre), L"registro_%02d.txt", i + 1);
        if (!Ruta_Unir(ruta, dir, nombre)) return FALSE;
        if (Presente(ruta) || GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) continue;
        if (i == g.d.p16mayor) Cad_Copiar(bits, N(bits), P16_BITS);
        else {
            UINT v;
            do { v = Azar(256); } while (v == 100);
            for (int k = 0; k < 8; k++) bits[k] = (v & (0x80u >> k)) ? L'1' : L'0';
            bits[8] = 0;
        }
        if (!Registro16(ruta, g.d.p16tam[i], bits)) return FALSE;
    }
    return TRUE;
}

/* ================= Bonus ================= */

static BOOL GenB1(void)
{
    return CrearTexto(PUZ_B1, 0, g.caso, L"pagina.html", B1_HTML, 0);
}

static BOOL GenB2(void)
{
    return CrearImagenTexto(PUZ_B1 + 1, 0, g.caso, L"mitad_A.bmp", 500, 250, B2_TEXTO_A, 150) &&
           CrearImagenTexto(PUZ_B1 + 1, 1, g.caso, L"mitad_B.bmp", 500, 250, B2_TEXTO_B, 150);
}

/* Pesos\a.txt, b.txt y c.txt con los tamaños guardados (la respuesta no cambia si los editan) */
static BOOL GenB3(void)
{
    static const WCHAR *nombres[3] = { L"a.txt", L"b.txt", L"c.txt" };
    WCHAR dir[RUTA];
    if (!CrearCarpeta(PUZ_B1 + 2, 0, g.caso, L"Pesos", 0, dir)) return FALSE;
    for (int i = 0; i < 3; i++) {
        WCHAR ruta[RUTA];
        if (!Ruta_Unir(ruta, dir, nombres[i])) return FALSE;
        if (GetFileAttributesW(ruta) != INVALID_FILE_ATTRIBUTES) continue;
        if (!TextoDeTamano(ruta, g.d.b3tam[i], B3_LINEA, B3_RELLENO)) return FALSE;
    }
    return TRUE;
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
        case 6: ok = Gen06(); break;
        case 7: ok = Gen07(); break;
        case 8: ok = Gen08(); break;
        case 9: ok = Gen09(); break;
        case 10: ok = Gen10(); break;
        case 11: ok = Gen11(); break;
        case 12: ok = Gen12(); break;
        case 14: ok = Gen14(); break;
        case 15: ok = Gen15(); break;
        case 16: ok = Gen16(); break;
        case PUZ_B1:     ok = GenB1(); break;
        case PUZ_B1 + 1: ok = GenB2(); break;
        case PUZ_B1 + 2: ok = GenB3(); break;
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

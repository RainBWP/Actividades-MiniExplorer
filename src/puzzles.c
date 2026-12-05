/* puzzles.c - Generación y validación de cada puzzle, y textos de la tabla */
#include "app.h"
#define CONTENIDO_TABLAS
#include "contenido.h"

static BOOL Valido(int id) { return id >= 1 && id <= NUM_RETOS; }

const WCHAR *Puzzle_Titulo(int id) { return Valido(id) ? k_puz[id].titulo : L""; }
WCHAR        Puzzle_Letra(int id)  { return Valido(id) ? k_puz[id].letra : 0; }
const WCHAR *Puzzle_Sabias(int id) { return Valido(id) ? k_puz[id].sabias : NULL; }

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

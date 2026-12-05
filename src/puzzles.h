/* puzzles.h - Generación y validación de cada puzzle, y textos de la tabla */
#ifndef PUZZLES_H
#define PUZZLES_H

const WCHAR *Puzzle_Titulo(int id);
WCHAR        Puzzle_Letra(int id);
const WCHAR *Puzzle_Sabias(int id);
void         Puzzle_Kicker(int id, WCHAR *out, size_t cap);  /* "acto 2 · puzzle 7 de 16" */
void         Puzzle_ArmarTextos(int id);                     /* llena g.instr y g.pistaTxt */
int          Puzzle_Acto(int id);                            /* 1..3; 4 = final; 0 = bonus */

#endif

/* puzzles.h - Generación y validación de cada puzzle, y textos de la tabla */
#ifndef PUZZLES_H
#define PUZZLES_H

const WCHAR *Puzzle_Titulo(int id);
WCHAR        Puzzle_Letra(int id);
const WCHAR *Puzzle_Sabias(int id);
void         Puzzle_Kicker(int id, WCHAR *out, size_t cap);  /* "acto 2 · puzzle 7 de 16" */
int          Puzzle_Acto(int id);                            /* 1..3; 4 = final; 0 = bonus */
void         Puzzle_ArmarTextos(int id);                     /* llena g.instr y g.pistaTxt */
BOOL         Puzzle_TieneClave(int id);                      /* FALSE en el 11 (botón revisar) */

void         Juego_NuevosDatos(Juego *j);                    /* datos aleatorios de una partida nueva */
void         Juego_DatosV1(Datos *d);                        /* frase y contraseñas de partidas v1 */
BOOL         Puzzle_Preparar(int id);                        /* crea lo que falte, arma textos y clave */
BOOL         Puzzle_Comprobar(const WCHAR *texto);           /* compara con g.clave (normalizado) */
void         Puzzle_ClaveMostrable(int id, WCHAR *out, size_t cap); /* para el maestro y DEV */
BOOL         Puzzle_Revisar11(WCHAR *msg, size_t cap);       /* TRUE = las 5 fotos bien */
void         Puzzle_Mapeo11(WCHAR *out, size_t cap);         /* nombre feo -> Viaje_0n.bmp */

#endif

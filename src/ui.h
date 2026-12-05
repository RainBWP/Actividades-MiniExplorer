/* ui.h - Interfaz pintada a mano (GDI) con el diseño RainBW */
#ifndef UI_H
#define UI_H

int    S(int v);                                       /* escala unidades lógicas a píxeles */
void   Ui_CargarFuentesEmpotradas(HINSTANCE hInst);
BOOL   Ui_LeerTema(void);                              /* TRUE si cambió */
void   Ui_AplicarTema(HWND hwnd);
void   Ui_PrepararBoton(HWND boton, BOOL invertido);   /* botón owner-draw con estilo RainBW */
void   Ui_CrearControles(HWND hwnd);
void   Ui_AjustarDpi(HWND hwnd, UINT dpi, const RECT *sugerido);
void   Ui_Distribuir(void);
void   Ui_ActualizarPistas(void);
void   Ui_RepintarTiempo(void);
void   Ui_Pintar(HWND hwnd, HDC hdc);
void   Ui_DibujarBoton(const DRAWITEMSTRUCT *di);
HBRUSH Ui_ColorEdit(HDC hdc);
void   Ui_Liberar(void);

#endif

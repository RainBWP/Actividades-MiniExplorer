/* ui.c - Interfaz pintada a mano (GDI) con el diseño RainBW de CLAUDE.md:
   4 colores, esquinas rectas, bordes gruesos, sin sombras, header invertido */
#include "app.h"
#include "contenido.h"

Ui ui;

#define BASE_W 900          /* tamaño lógico del área cliente (a 96 DPI) */
#define BASE_H 640
#define MARGEN_BOTON 4      /* banda alrededor del botón para el anillo de foco (2px + 2px de separación) */
#define HEADER_H 124

static int g_fuentesEmpotradas = 0;
static WCHAR caraTitulo[LF_FACESIZE], caraNegra[LF_FACESIZE], caraSans[LF_FACESIZE], caraCond[LF_FACESIZE];
static int pesoTitulo = 1000, pesoNegra = 900;

int S(int v)
{
    float f = (float)v * ui.escala;
    return (int)(f >= 0 ? f + 0.5f : f - 0.5f);
}

static RECT R(int x, int y, int w, int h)
{
    RECT r = { S(x), S(y), S(x + w), S(y + h) };
    return r;
}

/* ================= Tema claro / oscuro ================= */

BOOL Ui_LeerTema(void)
{
    BOOL oscuro = FALSE;
#if defined(FORZAR_OSCURO)          /* solo para probar: -DFORZAR_OSCURO / -DFORZAR_CLARO */
    oscuro = TRUE;
#elif defined(FORZAR_CLARO)
    oscuro = FALSE;
#else
    DWORD v = 1, tam = sizeof v;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &v, &tam) == ERROR_SUCCESS)
        oscuro = (v == 0);
#endif
    BOOL cambio = !ui.brFondo || oscuro != ui.t.oscuro;
    ui.t.oscuro = oscuro;
    ui.t.texto  = oscuro ? RB_AMARILLO : RB_NEGRO;
    ui.t.fondo  = oscuro ? RB_NEGRO : RB_AMARILLO;
    ui.t.acento = RB_BLANCO;      /* borde de botones */
    ui.t.deshab = RB_GRIS;        /* solo para deshabilitado / pendiente */
    if (cambio) {
        if (ui.brFondo) DeleteObject(ui.brFondo);
        ui.brFondo = CreateSolidBrush(ui.t.fondo);
    }
    return cambio;
}

typedef HRESULT (WINAPI *PFN_DwmAtributo)(HWND, DWORD, LPCVOID, DWORD);

/* Barra de título oscura (dwmapi se carga en tiempo de ejecución) y repintado completo */
void Ui_AplicarTema(HWND hwnd)
{
    static PFN_DwmAtributo fn = NULL;
    static BOOL buscado = FALSE;
    if (!buscado) {
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (dwm) fn = (PFN_DwmAtributo)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute");
        buscado = TRUE;
    }
    if (fn && hwnd) {
        BOOL val = ui.t.oscuro;
        if (FAILED(fn(hwnd, 20, &val, sizeof val))) fn(hwnd, 19, &val, sizeof val);
    }
    if (hwnd) RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

/* ================= Fuentes ================= */

static BOOL CALLBACK EnumFuente(HMODULE mod, LPCWSTR tipo, LPWSTR nombre, LONG_PTR param)
{
    (void)param;
    HRSRC res = FindResourceW(mod, nombre, tipo);
    if (!res) return TRUE;
    HGLOBAL hg = LoadResource(mod, res);
    DWORD tam = SizeofResource(mod, res);
    void *datos = hg ? LockResource(hg) : NULL;
    DWORD cuantas = 0;
    if (datos && tam && AddFontMemResourceEx(datos, tam, NULL, &cuantas) && cuantas)
        g_fuentesEmpotradas++;
    return TRUE;
}

void Ui_CargarFuentesEmpotradas(HINSTANCE hInst)
{
#ifdef FORZAR_SEGOE                  /* solo para probar el respaldo sin fuentes empotradas */
    (void)hInst;
    return;
#else
    EnumResourceNamesW(hInst, L"FUENTE", EnumFuente, 0);
#endif
}

static HFONT Crear(const WCHAR *cara, int px, int peso)
{
    return CreateFontW(-S(px), 0, 0, 0, peso, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, cara);
}

/* ¿GDI entrega de verdad esa cara (y no una sustituta)? */
static BOOL Disponible(const WCHAR *cara, int peso)
{
    WCHAR real[LF_FACESIZE] = L"";
    HFONT f = CreateFontW(-20, 0, 0, 0, peso, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                          CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, cara);
    if (!f) return FALSE;
    HDC dc = GetDC(NULL);
    HGDIOBJ v = SelectObject(dc, f);
    GetTextFaceW(dc, LF_FACESIZE, real);
    SelectObject(dc, v);
    ReleaseDC(NULL, dc);
    DeleteObject(f);
    return Cad_IgualSinMayus(real, cara);
}

/* Sofia Sans empotradas; si no están, Segoe UI (Black para títulos si existe) */
static void ElegirCaras(void)
{
    ui.sofia = g_fuentesEmpotradas > 0 &&
               Disponible(L"Sofia Sans ExtraBlack", 1000) && Disponible(L"Sofia Sans Black", 900) &&
               Disponible(L"Sofia Sans", FW_NORMAL) && Disponible(L"Sofia Sans Condensed", FW_NORMAL);
    if (ui.sofia) {
        Cad_Copiar(caraTitulo, LF_FACESIZE, L"Sofia Sans ExtraBlack");
        Cad_Copiar(caraNegra, LF_FACESIZE, L"Sofia Sans Black");
        Cad_Copiar(caraSans, LF_FACESIZE, L"Sofia Sans");
        Cad_Copiar(caraCond, LF_FACESIZE, L"Sofia Sans Condensed");
        pesoTitulo = 1000;
        pesoNegra = 900;
    } else {
        BOOL black = Disponible(L"Segoe UI Black", FW_BLACK);
        Cad_Copiar(caraTitulo, LF_FACESIZE, black ? L"Segoe UI Black" : L"Segoe UI");
        Cad_Copiar(caraNegra, LF_FACESIZE, black ? L"Segoe UI Black" : L"Segoe UI");
        Cad_Copiar(caraSans, LF_FACESIZE, L"Segoe UI");
        Cad_Copiar(caraCond, LF_FACESIZE, L"Segoe UI");
        pesoTitulo = black ? FW_BLACK : FW_BOLD;
        pesoNegra = black ? FW_BLACK : FW_BOLD;
    }
}

static void BorrarFuentes(void)
{
    HFONT *f[] = { &ui.fTitulo, &ui.fKicker, &ui.fSubHeader, &ui.fH1, &ui.fH2, &ui.fH3, &ui.fInstr, &ui.fInstrB,
                   &ui.fInstr22, &ui.fInstr22B, &ui.fTexto, &ui.fTextoB, &ui.fChico, &ui.fChicoB, &ui.fBoton,
                   &ui.fEdit, &ui.fNotaHeader, &ui.fLetraGrande, &ui.fLetraMeta, &ui.fDlg, &ui.fDlgB };
    for (size_t i = 0; i < sizeof f / sizeof f[0]; i++)
        if (*f[i]) { DeleteObject(*f[i]); *f[i] = NULL; }
}

static void CrearFuentes(void)
{
    static BOOL elegidas = FALSE;
    if (!elegidas) { ElegirCaras(); elegidas = TRUE; }
    BorrarFuentes();
    ui.fTitulo      = Crear(caraTitulo, 58, pesoTitulo);   /* título del header, MAYÚSCULAS */
    ui.fKicker      = Crear(caraSans, 20, FW_NORMAL);
    ui.fSubHeader   = Crear(caraCond, 21, FW_NORMAL);
    ui.fH1          = Crear(caraNegra, 34, pesoNegra);
    ui.fH2          = Crear(caraNegra, 26, pesoNegra);
    ui.fH3          = Crear(caraNegra, 21, pesoNegra);
    ui.fInstr       = Crear(caraCond, 28, FW_NORMAL);      /* instrucción del puzzle */
    ui.fInstrB      = Crear(caraCond, 28, FW_BOLD);
    ui.fInstr22     = Crear(caraCond, 22, FW_NORMAL);
    ui.fInstr22B    = Crear(caraCond, 22, FW_BOLD);
    ui.fTexto       = Crear(caraCond, 20, FW_NORMAL);
    ui.fTextoB      = Crear(caraCond, 20, FW_BOLD);
    ui.fChico       = Crear(caraCond, 17, FW_NORMAL);
    ui.fChicoB      = Crear(caraCond, 17, FW_BOLD);
    ui.fBoton       = Crear(caraCond, 21, FW_BOLD);
    ui.fEdit        = Crear(caraCond, 26, FW_NORMAL);
    ui.fNotaHeader  = Crear(caraTitulo, 62, pesoTitulo);   /* cronómetro del header */
    ui.fLetraGrande = Crear(caraTitulo, 132, pesoTitulo);  /* letra ganada */
    ui.fLetraMeta   = Crear(caraNegra, 40, pesoNegra);     /* letras revueltas de la meta */
    ui.fDlg         = Crear(caraCond, 17, FW_NORMAL);
    ui.fDlgB        = Crear(caraNegra, 17, pesoNegra);
}

/* ================= DPI y tamaño de ventana ================= */

typedef UINT (WINAPI *PFN_DpiVentana)(HWND);
typedef BOOL (WINAPI *PFN_AjustarDpi)(LPRECT, DWORD, BOOL, DWORD, UINT);

static UINT DpiDe(HWND hwnd)
{
#ifdef FORZAR_DPI                    /* solo para probar el diseño a otra escala: -DFORZAR_DPI=144 */
    (void)hwnd;
    return FORZAR_DPI;
#else
    static PFN_DpiVentana fn = NULL;
    static BOOL buscado = FALSE;
    if (!buscado) {
        fn = (PFN_DpiVentana)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
        buscado = TRUE;
    }
    if (fn && hwnd) return fn(hwnd);
    HDC dc = GetDC(NULL);
    UINT d = (UINT)GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    return d ? d : 96;
#endif
}

static void AjustarRect(RECT *r, UINT dpi)
{
    static PFN_AjustarDpi fn = NULL;
    static BOOL buscado = FALSE;
    if (!buscado) {
        fn = (PFN_AjustarDpi)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi");
        buscado = TRUE;
    }
    if (fn) fn(r, ESTILO_VENTANA, FALSE, 0, dpi);
    else AdjustWindowRectEx(r, ESTILO_VENTANA, FALSE, 0);
}

/* Calcula escala (DPI, y que quepa en la pantalla), recrea fuentes y coloca la ventana */
void Ui_AjustarDpi(HWND hwnd, UINT dpi, const RECT *sugerido)
{
    if (!dpi) dpi = DpiDe(hwnd);
    ui.dpi = dpi;
    HMONITOR mon = sugerido ? MonitorFromRect(sugerido, MONITOR_DEFAULTTONEAREST)
                            : MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi;
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(mon, &mi);
    RECT area = mi.rcWork;

    float esc = (float)dpi / 96.0f;
    RECT rc = { 0, 0, (LONG)(BASE_W * esc + 0.5f), (LONG)(BASE_H * esc + 0.5f) };
    AjustarRect(&rc, dpi);
    int extraW = (rc.right - rc.left) - (int)(BASE_W * esc + 0.5f);
    int extraH = (rc.bottom - rc.top) - (int)(BASE_H * esc + 0.5f);
    int libreW = (area.right - area.left) - extraW;
    int libreH = (area.bottom - area.top) - extraH;
    if (BASE_W * esc > libreW || BASE_H * esc > libreH) {     /* pantalla chica: reduce */
        float fw = (float)libreW / (BASE_W * esc), fh = (float)libreH / (BASE_H * esc);
        esc *= (fw < fh ? fw : fh);
    }
    ui.escala = esc;
    ui.ancho = (int)(BASE_W * esc + 0.5f);
    ui.alto  = (int)(BASE_H * esc + 0.5f);
    CrearFuentes();
    if (ui.hEditNombre) SendMessageW(ui.hEditNombre, WM_SETFONT, (WPARAM)ui.fEdit, TRUE);
    if (ui.hEditClave)  SendMessageW(ui.hEditClave,  WM_SETFONT, (WPARAM)ui.fEdit, TRUE);

    RECT v = { 0, 0, ui.ancho, ui.alto };
    AjustarRect(&v, dpi);
    int w = v.right - v.left, h = v.bottom - v.top;
    int cx, cy;
    if (sugerido) { cx = (sugerido->left + sugerido->right) / 2; cy = (sugerido->top + sugerido->bottom) / 2; }
    else          { cx = (area.left + area.right) / 2;          cy = (area.top + area.bottom) / 2; }
    int x = cx - w / 2, y = cy - h / 2;
    if (x + w > area.right) x = area.right - w;
    if (y + h > area.bottom) y = area.bottom - h;
    if (x < area.left) x = area.left;
    if (y < area.top) y = area.top;
    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    Ui_Distribuir();
    InvalidateRect(hwnd, NULL, TRUE);
}

/* ================= Controles ================= */

static LRESULT CALLBACK BotonProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref)
{
    (void)ref;
    switch (m) {
    case WM_MOUSEMOVE:
        if (ui.hover != h) {
            HWND antes = ui.hover;
            ui.hover = h;
            if (antes) InvalidateRect(antes, NULL, FALSE);
            InvalidateRect(h, NULL, FALSE);
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
            TrackMouseEvent(&t);
        }
        break;
    case WM_MOUSELEAVE:
        if (ui.hover == h) { ui.hover = NULL; InvalidateRect(h, NULL, FALSE); }
        break;
    case WM_SETCURSOR:
        if (IsWindowEnabled(h)) { SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_HAND)); return TRUE; }
        SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_NO));       /* cursor: not-allowed */
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, BotonProc, id);
        break;
    }
    return DefSubclassProc(h, m, w, l);
}

/* invertido = el botón está sobre un bloque invertido (para pintar bien la banda del foco) */
void Ui_PrepararBoton(HWND boton, BOOL invertido)
{
    SetWindowLongPtrW(boton, GWLP_USERDATA, (LONG_PTR)invertido);
    SetWindowSubclass(boton, BotonProc, 1, 0);
}

static HWND CrearBoton(HWND padre, int id, const WCHAR *texto, BOOL invertido)
{
    HWND b = CreateWindowExW(0, L"BUTTON", texto, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                             0, 0, 10, 10, padre, (HMENU)(INT_PTR)id, g.hInst, NULL);
    Ui_PrepararBoton(b, invertido);
    return b;
}

static HWND CrearEdit(HWND padre, int id, DWORD estilo, int limite, const WCHAR *ayuda)
{
    HWND e = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | estilo,
                             0, 0, 10, 10, padre, (HMENU)(INT_PTR)id, g.hInst, NULL);
    SendMessageW(e, EM_SETLIMITTEXT, (WPARAM)limite, 0);
    SendMessageW(e, EM_SETCUEBANNER, TRUE, (LPARAM)ayuda);   /* visible aunque tenga el foco */
    return e;
}

void Ui_CrearControles(HWND hwnd)
{
    Ui_LeerTema();
    ui.hEditNombre   = CrearEdit(hwnd, IDC_NOMBRE, 0, 30, T_AYUDA_NOMBRE);
    ui.hBtnEmpezar   = CrearBoton(hwnd, IDC_EMPEZAR, T_EMPEZAR, FALSE);
    ui.hBtnContinuar = CrearBoton(hwnd, IDC_CONTINUAR, T_CONTINUAR, FALSE);
    ui.hBtnNuevo     = CrearBoton(hwnd, IDC_NUEVO, T_NUEVO, FALSE);
    ui.hEditClave    = CrearEdit(hwnd, IDC_CLAVE, 0, 60, T_AYUDA_CLAVE);
    ui.hBtnComprobar = CrearBoton(hwnd, IDC_COMPROBAR, T_COMPROBAR, FALSE);
    ui.hBtnRevisar   = CrearBoton(hwnd, IDC_REVISAR, T_REVISAR, FALSE);
    ui.hBtnAbrir     = CrearBoton(hwnd, IDC_ABRIR, T_ABRIR, FALSE);
    ui.hBtnPista1    = CrearBoton(hwnd, IDC_PISTA1, L"", FALSE);
    ui.hBtnPista2    = CrearBoton(hwnd, IDC_PISTA2, L"", FALSE);
    ui.hBtnSiguiente = CrearBoton(hwnd, IDC_SIGUIENTE, T_SIGUIENTE, TRUE);   /* va sobre el bloque invertido */
    ui.hBtnTerminar  = CrearBoton(hwnd, IDC_TERMINAR, T_TERMINAR, FALSE);
    ui.hBtnSalir     = CrearBoton(hwnd, IDC_SALIR, T_SALIR, FALSE);
    ui.hBtnBonus     = CrearBoton(hwnd, IDC_BONUS, T_BTN_BONUS, FALSE);
    ui.hBtnVolver    = CrearBoton(hwnd, IDC_VOLVER, T_VOLVER_RES, FALSE);
    for (int i = 0; i < NUM_BONUS; i++) {
        WCHAR t[64];
        StringCchPrintfW(t, N(t), T_BONUS_BTN, i + 1, Puzzle_Titulo(PUZ_B1 + i));
        ui.hBtnB[i] = CrearBoton(hwnd, IDC_B1 + i, t, FALSE);
    }
}

/* ================= Distribución ================= */

/* Marcos de los campos de texto (los pinta la ventana principal) */
static RECT rcMarcoNombre, rcMarcoClave;

static void Colocar(HWND h, BOOL visible, RECT r)
{
    if (!h) return;
    if (visible) {
        SetWindowPos(h, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    } else if (IsWindowVisible(h)) {
        if (GetFocus() == h) SetFocus(g.hwnd);
        ShowWindow(h, SW_HIDE);
    }
}

/* El botón ocupa r; su ventana es un poco más grande para que quepa el anillo de foco */
static void ColocarBoton(HWND h, BOOL visible, RECT r)
{
    InflateRect(&r, S(MARGEN_BOTON), S(MARGEN_BOTON));
    Colocar(h, visible, r);
}

/* Coloca un EDIT centrado verticalmente dentro de su marco */
static void ColocarEdit(HWND e, BOOL visible, RECT marco)
{
    if (!visible) { Colocar(e, FALSE, marco); return; }
    HDC dc = GetDC(e);
    HGDIOBJ v = SelectObject(dc, ui.fEdit);
    TEXTMETRICW tm;
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, v);
    ReleaseDC(e, dc);
    int alto = tm.tmHeight + S(2);
    int pad = S(16);
    RECT r = { marco.left + pad, marco.top + (marco.bottom - marco.top - alto) / 2, marco.right - pad, 0 };
    r.bottom = r.top + alto;
    Colocar(e, TRUE, r);
}

/* Cambia el texto de un botón solo si es distinto (evita parpadeo cada segundo) */
static void TextoBoton(HWND b, const WCHAR *t)
{
    WCHAR actual[64];
    GetWindowTextW(b, actual, N(actual));
    if (wcscmp(actual, t)) SetWindowTextW(b, t);
}

static void Habilitar(HWND b, BOOL si)
{
    if (!IsWindowEnabled(b) == !si) return;           /* ya está como se pide */
    if (!si && GetFocus() == b) SetFocus(g.hwnd);
    EnableWindow(b, si);
}

/* Texto y estado de los botones de pista según el tiempo activo del reto */
void Ui_ActualizarPistas(void)
{
    if (!ui.hBtnPista1) return;
    DWORD seg = g.reg[g.actual].seg;
    HWND b[2] = { ui.hBtnPista1, ui.hBtnPista2 };
    DWORD umbral[2] = { PISTA1_SEG, PISTA2_SEG };
    for (int i = 0; i < 2; i++) {
        WCHAR t[64], falta[16];
        BOOL abierta = (g.reg[g.actual].pistas & (1 << i)) != 0, lista = seg >= umbral[i];
        if (abierta) StringCchPrintfW(t, N(t), T_PISTA_ABIERTA, i + 1);
        else if (lista) StringCchPrintfW(t, N(t), T_PISTA_FMT, i + 1);
        else {
            FormatoTiempo(umbral[i] - seg, falta, N(falta));
            StringCchPrintfW(t, N(t), T_PISTA_EN_FMT, i + 1, falta);
        }
        TextoBoton(b[i], t);
        Habilitar(b[i], lista && !abierta);
    }
}

void Ui_Distribuir(void)
{
    if (!ui.hBtnEmpezar) return;
    BOOL inicio = g.pantalla == PANT_INICIO;
    BOOL puzzle = g.pantalla == PANT_PUZZLE;
    BOOL jugando = puzzle && !g.resuelto;

    rcMarcoNombre = R(36, 192, 520, 60);
    ColocarEdit(ui.hEditNombre, inicio, rcMarcoNombre);
    ColocarBoton(ui.hBtnEmpezar, inicio, R(580, 192, 220, 60));
    ColocarBoton(ui.hBtnContinuar, inicio && g.hayPartida, R(60, 340, 200, 52));
    ColocarBoton(ui.hBtnNuevo, inicio && g.hayPartida, R(280, 340, 240, 52));

    BOOL conClave = Puzzle_TieneClave(g.actual);          /* el 11 se revisa con un botón */
    int dy = g.actual == PUZ_META ? 26 : 0;               /* la meta baja todo para sus 16 letras */
    rcMarcoClave = R(36, 304 + dy, 560, 52);
    ColocarEdit(ui.hEditClave, jugando && conClave, rcMarcoClave);
    ColocarBoton(ui.hBtnComprobar, jugando && conClave, R(612, 304 + dy, 252, 52));
    ColocarBoton(ui.hBtnRevisar, jugando && !conClave, R(36, 304 + dy, 252, 52));
    ColocarBoton(ui.hBtnAbrir, jugando && g.actual != PUZ_META, R(36, 420 + dy, 300, 52));
    ColocarBoton(ui.hBtnPista1, jugando, R(352, 420 + dy, 248, 52));
    ColocarBoton(ui.hBtnPista2, jugando, R(616, 420 + dy, 248, 52));
    if (puzzle) Ui_ActualizarPistas();

    const WCHAR *sig = g.actual >= PUZ_B1 ? T_VOLVER_LISTA : g.actual == NUM_PUZZLES ? T_IR_META : T_SIGUIENTE;
    TextoBoton(ui.hBtnSiguiente, sig);
    ColocarBoton(ui.hBtnSiguiente, puzzle && g.resuelto, R(604, 508, 236, 52));

    BOOL res = g.pantalla == PANT_RESULTADOS, limpio = g.limpiezaPendientes >= 0;
    ColocarBoton(ui.hBtnTerminar, res && !limpio, R(604, 560, 260, 52));
    ColocarBoton(ui.hBtnSalir, res && limpio, R(604, 560, 260, 52));
    ColocarBoton(ui.hBtnBonus, res && !limpio, R(36, 560, 220, 52));

    BOOL bonus = g.pantalla == PANT_BONUS;
    for (int i = 0; i < NUM_BONUS; i++) ColocarBoton(ui.hBtnB[i], bonus, R(36, 160 + i * 72, 300, 52));
    /* "volver": en la lista regresa a resultados; dentro de un bonus sin resolver, a la lista */
    BOOL enBonus = jugando && g.actual >= PUZ_B1;
    TextoBoton(ui.hBtnVolver, enBonus ? T_VOLVER_LISTA : T_VOLVER_RES);
    ColocarBoton(ui.hBtnVolver, bonus || enBonus, enBonus ? R(36, 580, 260, 52) : R(36, 560, 260, 52));
}

/* ================= Primitivas de dibujo (todo recto) ================= */

static void Rect(HDC dc, RECT r, COLORREF c)
{
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

/* Rectángulo con borde interior de 'grosor' (0 = sin borde) */
static void Caja(HDC dc, RECT r, COLORREF relleno, COLORREF borde, int grosor)
{
    if (grosor > 0) {
        Rect(dc, r, borde);
        InflateRect(&r, -grosor, -grosor);
    }
    Rect(dc, r, relleno);
}

/* Solo el borde (sin relleno) */
static void Marco(HDC dc, RECT r, COLORREF c, int g_)
{
    RECT a = { r.left, r.top, r.right, r.top + g_ }, b = { r.left, r.bottom - g_, r.right, r.bottom };
    RECT i = { r.left, r.top, r.left + g_, r.bottom }, d = { r.right - g_, r.top, r.right, r.bottom };
    Rect(dc, a, c); Rect(dc, b, c); Rect(dc, i, c); Rect(dc, d, c);
}

static void Texto(HDC dc, const WCHAR *t, RECT r, HFONT f, COLORREF c, UINT formato)
{
    HGDIOBJ v = SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, t, -1, &r, formato | DT_NOPREFIX);
    SelectObject(dc, v);
}

static int AnchoTexto(HDC dc, const WCHAR *t, HFONT f)
{
    SIZE sz;
    HGDIOBJ v = SelectObject(dc, f);
    GetTextExtentPoint32W(dc, t, (int)wcslen(t), &sz);
    SelectObject(dc, v);
    return sz.cx;
}

/* Pluma de trazo con remates y uniones redondeados (estilo coolicons) */
static HPEN Pluma(int grosor, COLORREF c)
{
    LOGBRUSH lb = { BS_SOLID, c, 0 };
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND, (DWORD)(grosor > 1 ? grosor : 1),
                        &lb, 0, NULL);
}

/* Lupa de trazo: anillo y mango (mismo dibujo que el ícono de la app) */
static void IconoLupa(HDC dc, int x, int y, int tam, int grosor, COLORREF c)
{
    HPEN p = Pluma(grosor, c);
    HGDIOBJ vp = SelectObject(dc, p), vb = SelectObject(dc, GetStockObject(NULL_BRUSH));
    int cx = x + tam * 42 / 100, cy = y + tam * 42 / 100, r = tam * 24 / 100;
    Ellipse(dc, cx - r, cy - r, cx + r, cy + r);
    HPEN m = Pluma(grosor * 4 / 3, c);
    SelectObject(dc, m);
    int d = r * 7071 / 10000 + grosor / 3;
    MoveToEx(dc, cx + d, cy + d, NULL);
    LineTo(dc, x + tam * 82 / 100, y + tam * 82 / 100);
    SelectObject(dc, vp);
    SelectObject(dc, vb);
    DeleteObject(p);
    DeleteObject(m);
}

/* Carpeta de trazo: pestaña arriba a la izquierda y cuerpo */
static void IconoCarpeta(HDC dc, int x, int y, int w, int h, COLORREF c)
{
    HPEN p = Pluma(S(3), c);
    HGDIOBJ vp = SelectObject(dc, p), vb = SelectObject(dc, GetStockObject(NULL_BRUSH));
    int t = h / 4;
    POINT pt[7] = { { x, y + h }, { x, y }, { x + w * 2 / 5, y }, { x + w / 2, y + t },
                    { x + w, y + t }, { x + w, y + h }, { x, y + h } };
    Polyline(dc, pt, 7);
    SelectObject(dc, vp);
    SelectObject(dc, vb);
    DeleteObject(p);
}

static void IconoPalomita(HDC dc, int cx, int cy, int tam, COLORREF c)
{
    HPEN p = Pluma(S(8), c);
    HGDIOBJ vp = SelectObject(dc, p);
    POINT pt[3] = { { cx - tam / 2, cy }, { cx - tam / 7, cy + tam * 3 / 8 }, { cx + tam / 2, cy - tam * 3 / 8 } };
    Polyline(dc, pt, 3);
    SelectObject(dc, vp);
    DeleteObject(p);
}

/* ---------- Texto con chips ----------
   Lo que va entre *asteriscos* se dibuja como "chip" invertido (fondo color de texto).
   Respeta \n, parte por palabras y corta palabras muy largas (rutas). Devuelve el alto usado. */
typedef struct { const WCHAR *s; int n; BOOL neg, esp, ini, fin; int saltos; } Pieza;
#define MAX_PIEZAS 512

static int TextoRico(HDC dc, const WCHAR *texto, RECT rc, HFONT fN, HFONT fB,
                     COLORREF col, COLORREF chip, COLORREF colChip, BOOL dibujar)
{
    static Pieza pz[MAX_PIEZAS];
    int np = 0, saltos = 0;
    BOOL neg = FALSE, esp = FALSE;
    for (const WCHAR *p = texto; *p && np < MAX_PIEZAS;) {
        if (*p == L'*') { neg = !neg; p++; continue; }
        if (*p == L' ') { esp = TRUE; p++; continue; }
        if (*p == L'\n') { saltos++; esp = FALSE; p++; continue; }
        const WCHAR *ini = p;
        while (*p && *p != L'*' && *p != L' ' && *p != L'\n') p++;
        pz[np].s = ini; pz[np].n = (int)(p - ini); pz[np].neg = neg; pz[np].esp = esp; pz[np].saltos = saltos;
        np++;
        esp = FALSE;
        saltos = 0;
    }
    for (int k = 0; k < np; k++) {
        pz[k].ini = pz[k].neg && (k == 0 || !pz[k - 1].neg || pz[k].saltos);
        pz[k].fin = pz[k].neg && (k == np - 1 || !pz[k + 1].neg || pz[k + 1].saltos);
    }
    HGDIOBJ viejo = SelectObject(dc, fN);
    TEXTMETRICW tm;
    GetTextMetricsW(dc, &tm);
    SIZE sz;
    GetTextExtentPoint32W(dc, L" ", 1, &sz);
    int wEsp = sz.cx, alto = tm.tmHeight, lh = tm.tmHeight + S(7), pad = S(5);
    int x = rc.left, y = rc.top;
    BOOL prevNeg = FALSE;
    int finChipX = -1;            /* dónde terminó el último chip de la línea (para cerrarlo al saltar) */
    SetBkMode(dc, TRANSPARENT);

#define NUEVA_LINEA() do { \
        if (dibujar && finChipX >= 0) { RECT cierre = { finChipX, y, finChipX + pad, y + alto }; Rect(dc, cierre, chip); } \
        finChipX = -1; x = rc.left; y += lh; prevNeg = FALSE; } while (0)

    for (int i = 0; i < np;) {
        if (pz[i].saltos && i > 0) { NUEVA_LINEA(); y += lh * (pz[i].saltos - 1) + S(4); }
        int j = i + 1;
        while (j < np && !pz[j].esp && !pz[j].saltos) j++;
        int wPal = 0;
        for (int k = i; k < j; k++) {
            SelectObject(dc, pz[k].neg ? fB : fN);
            GetTextExtentPoint32W(dc, pz[k].s, pz[k].n, &sz);
            wPal += sz.cx + (pz[k].neg && (pz[k].ini || x == rc.left) ? pad : 0) + (pz[k].fin ? pad : 0);
        }
        int wE = (x > rc.left && pz[i].esp) ? wEsp : 0;
        if (x > rc.left && x + wE + wPal > rc.right) { NUEVA_LINEA(); wE = 0; }
        if (dibujar && wE && prevNeg && pz[i].neg) {          /* el chip sigue sobre el espacio */
            RECT m = { x, y, x + wE, y + alto };
            Rect(dc, m, chip);
        }
        x += wE;
        for (int k = i; k < j; k++) {
            const WCHAR *s = pz[k].s;
            int n = pz[k].n;
            SelectObject(dc, pz[k].neg ? fB : fN);
            while (n > 0) {
                int padL = pz[k].neg && (pz[k].ini || x == rc.left || s != pz[k].s) ? pad : 0;
                int padR = pz[k].fin ? pad : 0;
                int cabe = 0;
                GetTextExtentExPointW(dc, s, n, rc.right - x - padL - padR, &cabe, NULL, &sz);
                BOOL todo = cabe >= n;
                if (!todo) {
                    padR = 0;
                    GetTextExtentExPointW(dc, s, n, rc.right - x - padL, &cabe, NULL, &sz);
                    if (cabe == 0 && x > rc.left) { NUEVA_LINEA(); continue; }
                    if (cabe == 0) cabe = 1;
                    if (cabe >= n) { cabe = n; todo = TRUE; }
                }
                GetTextExtentPoint32W(dc, s, cabe, &sz);
                int w = padL + sz.cx + (todo ? padR : 0);
                if (dibujar) {
                    if (pz[k].neg) {
                        RECT m = { x, y, x + w, y + alto };
                        Rect(dc, m, chip);
                        SetTextColor(dc, colChip);
                    } else {
                        SetTextColor(dc, col);
                    }
                    TextOutW(dc, x + padL, y, s, cabe);
                }
                x += w;
                finChipX = (pz[k].neg && !(todo && padR)) ? x : -1;
                s += cabe;
                n -= cabe;
                if (n > 0) NUEVA_LINEA();
            }
            prevNeg = pz[k].neg;
        }
        i = j;
    }
    if (dibujar && finChipX >= 0) { RECT cierre = { finChipX, y, finChipX + pad, y + alto }; Rect(dc, cierre, chip); }
#undef NUEVA_LINEA
    SelectObject(dc, viejo);
    return (y + alto) - rc.top;
}

/* Prueba la fuente grande y, si no cabe, las siguientes; dibuja centrado vertical (o arriba).
   col = color del texto; los chips usan col de fondo y 'fondo' de letra. */
static void TextoRicoAjustado(HDC dc, const WCHAR *t, RECT rc, HFONT fN, HFONT fB, HFONT fN2, HFONT fB2,
                              HFONT fN3, HFONT fB3, BOOL centrar, COLORREF col, COLORREF fondo)
{
    int alto = rc.bottom - rc.top;
    int h = TextoRico(dc, t, rc, fN, fB, 0, 0, 0, FALSE);
    if (h > alto && fN2) { fN = fN2; fB = fB2; h = TextoRico(dc, t, rc, fN, fB, 0, 0, 0, FALSE); }
    if (h > alto && fN3) { fN = fN3; fB = fB3; h = TextoRico(dc, t, rc, fN, fB, 0, 0, 0, FALSE); }
    RECT r = rc;
    if (centrar && h < alto) r.top += (alto - h) / 2;
    TextoRico(dc, t, r, fN, fB, col, col, fondo, TRUE);
}

/* ================= Pantallas ================= */

/* Header invertido: kicker + TÍTULO + subtítulo; a la derecha la lupa (inicio) o el cronómetro */
static void PintarHeader(HDC dc, const WCHAR *kicker, const WCHAR *subtitulo)
{
    COLORREF fondo = ui.t.texto, tinta = ui.t.fondo;
    RECT h = { 0, 0, ui.ancho, S(HEADER_H) };
    Rect(dc, h, fondo);
    Texto(dc, kicker, R(36, 12, 600, 28), ui.fKicker, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, T_TITULO_HEADER, R(34, 36, 640, 56), ui.fTitulo, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, subtitulo, R(36, 90, 520, 28), ui.fSubHeader, tinta,
          DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    if (g.pantalla == PANT_INICIO) {
        IconoLupa(dc, S(764), S(26), S(80), S(9), tinta);
        return;
    }
    if (g.pantalla == PANT_PUZZLE) {
        WCHAR t[16];
        FormatoTiempo(g.reg[g.actual].seg, t, N(t));
        Texto(dc, T_TIEMPO, R(664, 12, 200, 28), ui.fKicker, tinta, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        Texto(dc, t, R(564, 32, 300, 66), ui.fNotaHeader, tinta, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
#ifdef DEV
        WCHAR clave[128], linea[160];
        Puzzle_ClaveMostrable(g.actual, clave, N(clave));
        StringCchPrintfW(linea, N(linea), T_DEV_CLAVE_FMT, clave[0] ? clave : L"-");
        Texto(dc, linea, R(564, 96, 300, 22), ui.fChico, tinta, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_END_ELLIPSIS);
#endif
    }
}

/* 16 celdas: hecho = relleno texto; actual = borde 5 texto; pendiente = borde 3 gris */
static void PintarProgreso(HDC dc)
{
    BOOL enBonus = g.actual >= PUZ_B1;                  /* en bonus: 4 celdas b1..b4 */
    int total = enBonus ? NUM_BONUS : NUM_PUZZLES, primero = enBonus ? PUZ_B1 : 1;
    int x0 = S(36), x1 = S(864), y0 = S(136), y1 = S(164), gap = S(6);
    int ancho = (x1 - x0 - gap * (total - 1)) / total;
    for (int i = 0; i < total; i++) {
        int id = primero + i;
        RECT r = { x0 + i * (ancho + gap), y0, x0 + i * (ancho + gap) + ancho, y1 };
        if (i == total - 1) r.right = x1;
        BOOL hecho = g.reg[id].estado != EST_PENDIENTE;
        BOOL actual = id == g.actual && !hecho;
        WCHAR t[4];
        StringCchPrintfW(t, 4, enBonus ? T_BONUS_NUM : L"%d", i + 1);
        if (hecho) {
            Caja(dc, r, ui.t.texto, ui.t.texto, 0);
            Texto(dc, t, r, ui.fChicoB, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        } else if (actual) {
            Caja(dc, r, ui.t.fondo, ui.t.texto, S(5));
            Texto(dc, t, r, ui.fChicoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        } else {
            Caja(dc, r, ui.t.fondo, ui.t.deshab, S(3));
            Texto(dc, t, r, ui.fChico, ui.t.deshab, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
    }
}

/* Marco de campo de texto: borde blanco de 5px; con foco, contorno de 2px separado 2px */
static void PintarMarcoEdit(HDC dc, HWND e, RECT marco)
{
    if (!IsWindowVisible(e)) return;
    Caja(dc, marco, ui.t.fondo, ui.t.acento, S(5));
    if (GetFocus() == e) {
        RECT f = marco;
        InflateRect(&f, S(4), S(4));
        Marco(dc, f, ui.t.texto, S(2));
    }
}

static void PintarInicio(HDC dc)
{
    PintarHeader(dc, T_KICKER_INICIO, T_SUB_INICIO);
    Texto(dc, T_ESCRIBE_NOMBRE, R(36, 148, 600, 36), ui.fH2, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    PintarMarcoEdit(dc, ui.hEditNombre, rcMarcoNombre);

    if (g.hayPartida) {                         /* partida guardada: continuar o empezar de nuevo */
        WCHAR donde[48], tiempo[16], t[160];
        if (g.partidaPuzzle == -2) Cad_Copiar(donde, N(donde), T_PARTIDA_RES);
        else if (g.partidaPuzzle == -3 || g.partidaPuzzle >= PUZ_B1) Cad_Copiar(donde, N(donde), T_PARTIDA_BONUS);
        else if (g.partidaPuzzle == PUZ_META) Cad_Copiar(donde, N(donde), T_PARTIDA_META);
        else StringCchPrintfW(donde, N(donde), T_PARTIDA_PUZ_FMT, g.partidaPuzzle);
        FormatoTiempo(g.partidaSeg, tiempo, N(tiempo));
        StringCchPrintfW(t, N(t), T_PARTIDA_FMT, donde, tiempo);
        Caja(dc, R(36, 280, 828, 128), ui.t.fondo, ui.t.acento, S(5));
        Texto(dc, t, R(60, 292, 780, 36), ui.fTextoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    } else {
        Texto(dc, T_COMO_SE_JUEGA, R(36, 292, 600, 36), ui.fH2, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        static const WCHAR *titulos[3] = { T_PASO1_T, T_PASO2_T, T_PASO3_T };
        static const WCHAR *textos[3]  = { T_PASO1, T_PASO2, T_PASO3 };
        for (int i = 0; i < 3; i++) {
            RECT col = R(36 + i * 282, 338, 264, 140);
            RECT barra = { col.left, col.top, col.right, col.top + S(5) };
            Rect(dc, barra, ui.t.texto);
            RECT rt = { col.left, col.top + S(16), col.right, col.top + S(48) };
            Texto(dc, titulos[i], rt, ui.fH3, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
            RECT rd = { col.left, col.top + S(54), col.right - S(8), col.bottom };
            Texto(dc, textos[i], rd, ui.fTexto, ui.t.texto, DT_WORDBREAK | DT_LEFT);
        }
    }
    Texto(dc, T_NOTA_PISTAS, R(36, 506, 828, 30), ui.fTexto, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, T_NOTA_GUARDA, R(36, 538, 828, 30), ui.fTextoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
}

/* Libreta: las 16 letras; ganada = ficha invertida, pendiente = borde gris */
static void PintarLibreta(HDC dc)
{
    Texto(dc, T_LIBRETA, R(36, 584, 100, 44), ui.fH3, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    for (int i = 1; i <= NUM_PUZZLES; i++) {
        RECT r = R(140 + (i - 1) * 42, 586, 36, 40);
        if (g.reg[i].estado != EST_PENDIENTE) {
            WCHAR t[2] = { Puzzle_Letra(i), 0 };
            Caja(dc, r, ui.t.texto, ui.t.texto, 0);
            Texto(dc, t, r, ui.fH2, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        } else {
            Caja(dc, r, ui.t.fondo, ui.t.deshab, S(3));
        }
    }
}

/* Bloque invertido de acierto: letra ganada, "¿sabías que?" y botón siguiente */
static void PintarAcierto(HDC dc)
{
    COLORREF bloque = ui.t.texto, tinta = ui.t.fondo;
    Caja(dc, R(36, 304, 828, 268), bloque, bloque, 0);
    WCHAR letra = Puzzle_Letra(g.actual), t[160];
    if (letra) {
        WCHAR l[2] = { letra, 0 };
        Texto(dc, l, R(60, 320, 170, 200), ui.fLetraGrande, tinta, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        StringCchPrintfW(t, N(t), g.reg[g.actual].estado == EST_SALTADO ? T_SALTADO_FMT : T_GANASTE_FMT, letra);
    } else {
        RECT r = R(60, 320, 170, 200);
        IconoPalomita(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, S(110), tinta);
        Cad_Copiar(t, N(t), T_BONUS_RESUELTO);
    }
    Texto(dc, g.reg[g.actual].estado == EST_SALTADO ? T_SALTADO : T_CORRECTO, R(250, 320, 590, 44), ui.fH1, tinta,
          DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    TextoRico(dc, t, R(250, 372, 590, 30), ui.fTexto, ui.fTextoB, tinta, tinta, bloque, TRUE);
    const WCHAR *sabias = Puzzle_Sabias(g.actual);
    if (sabias) {
        Texto(dc, T_SABIAS, R(250, 408, 590, 28), ui.fH3, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        TextoRicoAjustado(dc, sabias, R(250, 438, 590, 64), ui.fTexto, ui.fTextoB, ui.fChico, ui.fChicoB,
                          NULL, NULL, FALSE, tinta, bloque);
    }
}

static void PintarPuzzle(HDC dc)
{
    WCHAR kicker[64], t[RUTA + 64];
    Puzzle_Kicker(g.actual, kicker, N(kicker));
    PintarHeader(dc, kicker, Puzzle_Titulo(g.actual));
    PintarProgreso(dc);
    BOOL meta = g.actual == PUZ_META;
    int dy = meta ? 26 : 0;
    TextoRicoAjustado(dc, g.instr, R(36, 176, 828, meta ? 60 : 92), ui.fInstr, ui.fInstrB, ui.fInstr22, ui.fInstr22B,
                      ui.fTexto, ui.fTextoB, FALSE, ui.t.texto, ui.t.fondo);
    if (meta) {                                 /* las 16 letras revueltas en fichas invertidas */
        for (int i = 0; i < NUM_PUZZLES && g.d.meta[i]; i++) {
            WCHAR l[2] = { g.d.meta[i], 0 };
            RECT r = R(36 + i * 52, 244, 46, 64);
            Caja(dc, r, ui.t.texto, ui.t.texto, 0);
            Texto(dc, l, r, ui.fLetraMeta, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
    } else {
        StringCchPrintfW(t, N(t), T_CASO_FMT, g.casoMostrar);
        TextoRico(dc, t, R(36, 272, 828, 24), ui.fChico, ui.fChicoB, ui.t.texto, ui.t.texto, ui.t.fondo, TRUE);
    }

    if (g.resuelto) {
        PintarAcierto(dc);
    } else {
        PintarMarcoEdit(dc, ui.hEditClave, rcMarcoClave);
        if (g.tipoMsg == MSG_CASI) {
            RECT r = R(36, 366 + dy, 828, 44);
            Caja(dc, r, ui.t.fondo, ui.t.acento, S(5));
            InflateRect(&r, -S(16), -S(5));
            TextoRicoAjustado(dc, g.mensaje, r, ui.fTextoB, ui.fTextoB, ui.fChicoB, ui.fChicoB, NULL, NULL, TRUE,
                              ui.t.texto, ui.t.fondo);
        } else if (g.tipoMsg == MSG_INFO) {
            TextoRicoAjustado(dc, g.mensaje, R(36, 366 + dy, 828, 44), ui.fTexto, ui.fTextoB, ui.fChico, ui.fChicoB,
                              NULL, NULL, TRUE, ui.t.texto, ui.t.fondo);
        }
        int abiertas = g.reg[g.actual].pistas & 3;
        if (abiertas) {
            WCHAR caja[1400] = L"", p[700];
            for (int i = 0; i < 2; i++) {
                if (!(abiertas & (1 << i))) continue;
                StringCchPrintfW(p, N(p), T_PISTA_ETIQ, i + 1, g.pistaTxt[i]);
                if (caja[0]) StringCchCatW(caja, N(caja), L"\n");
                StringCchCatW(caja, N(caja), p);
            }
            RECT r = R(36, 484 + dy, 828, 88);
            Caja(dc, r, ui.t.fondo, ui.t.acento, S(5));
            InflateRect(&r, -S(16), -S(10));
            TextoRicoAjustado(dc, caja, r, ui.fTexto, ui.fTextoB, ui.fChico, ui.fChicoB, NULL, NULL, TRUE,
                              ui.t.texto, ui.t.fondo);
        }
    }
    if (g.actual <= NUM_PUZZLES) PintarLibreta(dc);
}

/* Resultados: tiempo total, tabla de los 17 retos, bonus y dónde quedó el resultado */
static void PintarResultados(HDC dc)
{
    PintarHeader(dc, T_PARTIDA_RES, g.nombre);
    DWORD total = 0;
    for (int i = 1; i <= PUZ_META; i++) total += g.reg[i].seg;
    WCHAR t[RUTA + 96];
    FormatoTiempo(total, t, N(t));
    Caja(dc, R(36, 140, 200, 150), ui.t.texto, ui.t.texto, 0);
    Texto(dc, t, R(36, 140, 200, 150), ui.fNotaHeader, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    Texto(dc, T_TIEMPO_TOTAL, R(36, 296, 200, 32), ui.fH3, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

    /* Tabla en dos columnas: 1-9 y 10-17 */
    static const int col[6] = { 0, 24, 154, 208, 256, 302 };   /* #, puzzle, tiempo, pistas, fallos */
    for (int c = 0; c < 2; c++) {
        int x0 = 252 + c * 310, y = 140;
        const WCHAR *cab[5] = { L"#", T_COL_PUZZLE, T_COL_TIEMPO, T_COL_PISTAS, T_COL_FALLOS };
        for (int k = 0; k < 5; k++)
            Texto(dc, cab[k], R(x0 + col[k], y, col[k + 1] - col[k], 22), ui.fChicoB, ui.t.texto,
                  DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        RECT linea = R(x0, y + 23, 302, 2);
        Rect(dc, linea, ui.t.texto);
        int desde = c ? 10 : 1, hasta = c ? PUZ_META : 9;
        for (int i = desde; i <= hasta; i++) {
            y += 24;
            WCHAR v[5][64];
            const Registro *r = &g.reg[i];
            StringCchPrintfW(v[0], 64, L"%d", i);
            StringCchPrintfW(v[1], 64, L"%ls%ls", Puzzle_Titulo(i), r->estado == EST_SALTADO ? T_SALTADO_SUF : L"");
            FormatoTiempo(r->seg, v[2], 64);
            StringCchPrintfW(v[3], 64, L"%d", ((r->pistas & 1) ? 1 : 0) + ((r->pistas & 2) ? 1 : 0));
            StringCchPrintfW(v[4], 64, L"%d", r->fallos);
            for (int k = 0; k < 5; k++)
                Texto(dc, v[k], R(x0 + col[k], y + 2, col[k + 1] - col[k] - 4, 22), ui.fChico,
                      ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        }
    }

    /* Bonus: 4 celdas (hecho = relleno, pendiente = borde gris) */
    Texto(dc, T_BONUS_H, R(36, 392, 300, 32), ui.fH3, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    for (int i = 0; i < NUM_BONUS; i++) {
        const Registro *r = &g.reg[PUZ_B1 + i];
        RECT c = R(36 + i * 209, 428, 200, 56);
        WCHAR tiempo[16], celda[48];
        BOOL hecho = r->estado != EST_PENDIENTE;
        if (hecho) FormatoTiempo(r->seg, tiempo, N(tiempo));
        StringCchPrintfW(celda, N(celda), T_BONUS_CELDA, i + 1, hecho ? tiempo : T_PENDIENTE);
        if (hecho) {
            Caja(dc, c, ui.t.texto, ui.t.texto, 0);
            Texto(dc, celda, c, ui.fTextoB, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        } else {
            Caja(dc, c, ui.t.fondo, ui.t.deshab, S(3));
            Texto(dc, celda, c, ui.fTexto, ui.t.deshab, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
    }

    /* Dónde quedó el resultado y, después de limpiar, cómo quedó */
    if (g.rutaResultado[0]) StringCchPrintfW(t, N(t), T_RES_GUARDADO, g.rutaResultado);
    else Cad_Copiar(t, N(t), T_RES_NO_GUARDADO);
    TextoRico(dc, t, R(36, 500, 828, 26), ui.fTexto, ui.fTextoB, ui.t.texto, ui.t.texto, ui.t.fondo, TRUE);
    if (g.limpiezaPendientes >= 0) {
        if (g.limpiezaPendientes == 0) Cad_Copiar(t, N(t), T_LIMPIO_OK);
        else if (g.limpiezaPendientes == 1) Cad_Copiar(t, N(t), T_LIMPIO_RESTO1);
        else StringCchPrintfW(t, N(t), T_LIMPIO_RESTO, g.limpiezaPendientes);
        RECT r = R(36, 560, 552, 52);
        Caja(dc, r, ui.t.texto, ui.t.texto, 0);
        InflateRect(&r, -S(16), 0);
        Texto(dc, t, r, ui.fTextoB, ui.t.fondo, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    }
}

/* Lista de bonus: un botón por reto y su estado a la derecha */
static void PintarBonus(HDC dc)
{
    PintarHeader(dc, T_PARTIDA_BONUS, T_BONUS_SUB);
    for (int i = 0; i < NUM_BONUS; i++) {
        const Registro *r = &g.reg[PUZ_B1 + i];
        RECT fila = R(356, 160 + i * 72, 508, 52);
        WCHAR t[64], tiempo[16];
        if (r->estado == EST_RESUELTO) {
            int n = ((r->pistas & 1) ? 1 : 0) + ((r->pistas & 2) ? 1 : 0);
            FormatoTiempo(r->seg, tiempo, N(tiempo));
            StringCchPrintfW(t, N(t), n == 0 ? T_BONUS_HECHO : n == 1 ? T_BONUS_HECHO1 : T_BONUS_HECHO2, tiempo);
            IconoPalomita(dc, fila.left + S(16), (fila.top + fila.bottom) / 2, S(28), ui.t.texto);
            fila.left += S(44);
            Texto(dc, t, fila, ui.fTextoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        } else if (r->estado == EST_SALTADO) {
            Texto(dc, T_BONUS_SALTADO, fila, ui.fTextoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        } else {
            Texto(dc, T_PENDIENTE, fila, ui.fTexto, ui.t.deshab, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        }
    }
}

void Ui_Pintar(HWND hwnd, HDC hdc)
{
    RECT cli;
    GetClientRect(hwnd, &cli);
    HDC dc = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, cli.right, cli.bottom);
    HGDIOBJ vb = SelectObject(dc, bmp);
    Rect(dc, cli, ui.t.fondo);
    if (g.pantalla == PANT_INICIO) PintarInicio(dc);
    else if (g.pantalla == PANT_PUZZLE) PintarPuzzle(dc);
    else if (g.pantalla == PANT_RESULTADOS) PintarResultados(dc);
    else PintarBonus(dc);
    BitBlt(hdc, 0, 0, cli.right, cli.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, vb);
    DeleteObject(bmp);
    DeleteDC(dc);
}

/* Cada segundo: solo el cronómetro del header y los botones de pista */
void Ui_RepintarTiempo(void)
{
    RECT r = R(560, 0, 340, HEADER_H);
    InvalidateRect(g.hwnd, &r, FALSE);
    if (g.pantalla == PANT_PUZZLE && !g.resuelto) Ui_ActualizarPistas();
}

/* ================= Botón RainBW (owner-draw) =================
   Borde de 5px en color acento, fondo y texto de la página. Hover: borde color texto.
   Deshabilitado: borde y texto grises. Foco: contorno de 2px en acento, separado 2px. */
void Ui_DibujarBoton(const DRAWITEMSTRUCT *di)
{
    int w = di->rcItem.right - di->rcItem.left, h = di->rcItem.bottom - di->rcItem.top;
    HDC dc = CreateCompatibleDC(di->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(di->hDC, w, h);
    HGDIOBJ vb = SelectObject(dc, bmp);
    BOOL invertido = GetWindowLongPtrW(di->hwndItem, GWLP_USERDATA) != 0;
    RECT r = { 0, 0, w, h };
    Rect(dc, r, invertido ? ui.t.texto : ui.t.fondo);       /* banda exterior = lo que hay detrás */

    BOOL deshab = (di->itemState & ODS_DISABLED) != 0;
    BOOL pulsado = (di->itemState & ODS_SELECTED) != 0;
    BOOL encima = ui.hover == di->hwndItem;
    BOOL foco = (di->itemState & ODS_FOCUS) && !(di->itemState & ODS_NOFOCUSRECT);
    int m = S(MARGEN_BOTON);
    if (m * 2 >= w || m * 2 >= h) m = 0;
    RECT cuerpo = { m, m, w - m, h - m };
    COLORREF borde = deshab ? ui.t.deshab : (encima || pulsado) ? ui.t.texto : ui.t.acento;
    COLORREF tinta = deshab ? ui.t.deshab : ui.t.texto;
    Caja(dc, cuerpo, ui.t.fondo, borde, S(5));
    if (foco && !deshab && m) Marco(dc, r, ui.t.acento, S(2));
    WCHAR t[64];
    GetWindowTextW(di->hwndItem, t, 64);
    if (pulsado) OffsetRect(&cuerpo, 0, S(1));
    if (GetDlgCtrlID(di->hwndItem) == IDC_ABRIR) {      /* icono de carpeta a la izquierda del texto */
        int ic = S(20), sep = S(10), wt = AnchoTexto(dc, t, ui.fBoton);
        int x = (cuerpo.left + cuerpo.right - (ic + sep + wt)) / 2, cy = (cuerpo.top + cuerpo.bottom) / 2;
        IconoCarpeta(dc, x, cy - ic * 4 / 10, ic, ic * 8 / 10, tinta);
        cuerpo.left = x + ic + sep;
        Texto(dc, t, cuerpo, ui.fBoton, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    } else {
        Texto(dc, t, cuerpo, ui.fBoton, tinta, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
    BitBlt(di->hDC, di->rcItem.left, di->rcItem.top, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, vb);
    DeleteObject(bmp);
    DeleteDC(dc);
}

HBRUSH Ui_ColorEdit(HDC hdc)
{
    SetTextColor(hdc, ui.t.texto);
    SetBkColor(hdc, ui.t.fondo);
    return ui.brFondo;
}

void Ui_Liberar(void)
{
    BorrarFuentes();
    if (ui.brFondo) { DeleteObject(ui.brFondo); ui.brFondo = NULL; }
}

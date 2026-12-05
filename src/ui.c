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
    ui.hEditNombre = CrearEdit(hwnd, IDC_NOMBRE, 0, 30, T_AYUDA_NOMBRE);
    ui.hBtnEmpezar = CrearBoton(hwnd, IDC_EMPEZAR, T_EMPEZAR, FALSE);
}

/* ================= Distribución ================= */

/* Marcos de los campos de texto (los pinta la ventana principal) */
static RECT rcMarcoNombre;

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

void Ui_Distribuir(void)
{
    if (!ui.hBtnEmpezar) return;
    BOOL inicio = g.pantalla == PANT_INICIO;

    rcMarcoNombre = R(36, 192, 520, 60);
    ColocarEdit(ui.hEditNombre, inicio, rcMarcoNombre);
    ColocarBoton(ui.hBtnEmpezar, inicio, R(580, 192, 220, 60));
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

/* ================= Pantallas ================= */

/* Header invertido: kicker + TÍTULO + subtítulo (solo el header los lleva) */
static void PintarHeader(HDC dc, const WCHAR *kicker, const WCHAR *subtitulo)
{
    COLORREF fondo = ui.t.texto, tinta = ui.t.fondo;
    RECT h = { 0, 0, ui.ancho, S(HEADER_H) };
    Rect(dc, h, fondo);
    Texto(dc, kicker, R(36, 12, 600, 28), ui.fKicker, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, L"DETECTIVE DIGITAL", R(34, 36, 640, 56), ui.fTitulo, tinta, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, subtitulo, R(36, 90, 620, 28), ui.fSubHeader, tinta,
          DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    if (g.pantalla == PANT_INICIO)
        IconoLupa(dc, S(764), S(26), S(80), S(9), tinta);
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
    Texto(dc, T_NOTA_PISTAS, R(36, 506, 828, 30), ui.fTexto, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    Texto(dc, T_NOTA_GUARDA, R(36, 538, 828, 30), ui.fTextoB, ui.t.texto, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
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
    BitBlt(hdc, 0, 0, cli.right, cli.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, vb);
    DeleteObject(bmp);
    DeleteDC(dc);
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
    Texto(dc, t, cuerpo, ui.fBoton, tinta, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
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

/* main.c - Punto de entrada, ventana principal y flujo del juego */
#include "app.h"
#include "contenido.h"

Juego g;

/* ================= Flujo del juego ================= */

static void Refrescar(void)
{
    Ui_Distribuir();
    InvalidateRect(g.hwnd, NULL, FALSE);
}

static void AvisoNombre(void)
{
    EDITBALLOONTIP bt = { sizeof bt, T_FALTA_NOMBRE_T, T_FALTA_NOMBRE, TTI_INFO };
    SendMessageW(ui.hEditNombre, EM_SHOWBALLOONTIP, 0, (LPARAM)&bt);
    SetFocus(ui.hEditNombre);
}

/* "empezar": valida el nombre (2-30 caracteres, y que sirva para nombres de archivo) */
static void Inicio_Empezar(void)
{
    WCHAR nombre[64], archivo[32];
    GetWindowTextW(ui.hEditNombre, nombre, N(nombre));
    Cad_Recortar(nombre);
    for (WCHAR *p = nombre; *p; p++) if (*p == L'*' || *p == L'|' || *p == L'=') *p = L' ';
    Cad_Recortar(nombre);
    if (wcslen(nombre) < 2 || wcslen(nombre) > 30 || !NombreParaArchivo(nombre, archivo, N(archivo))) {
        AvisoNombre();
        return;
    }
    Cad_Copiar(g.nombre, N(g.nombre), nombre);
    Cad_Copiar(g.archivo, N(g.archivo), archivo);
    Refrescar();
}

/* ================= Ventana principal ================= */

/* Control que debe tener el foco si no hay uno guardado */
static HWND FocoPorDefecto(void)
{
    if (g.pantalla == PANT_INICIO) return ui.hEditNombre;
    return g.hwnd;
}

static LRESULT CALLBACK VentanaProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static HWND focoGuardado = NULL;
    switch (msg) {
    case WM_CREATE:
        g.hwnd = hwnd;
        Ui_CrearControles(hwnd);
        return 0;

    case WM_ACTIVATE:
        /* Al volver del Explorador, el foco regresa a donde estaba */
        if (LOWORD(wParam) == WA_INACTIVE) {
            HWND f = GetFocus();
            focoGuardado = (f && IsChild(hwnd, f)) ? f : NULL;
        } else if (!HIWORD(wParam)) {
            HWND f = focoGuardado;
            if (!f || !IsWindowVisible(f) || !IsWindowEnabled(f)) f = FocoPorDefecto();
            SetFocus(f);
            return 0;
        }
        break;

    case WM_SETCURSOR:                       /* botón deshabilitado: cursor "no permitido" */
        if (LOWORD(lParam) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            HWND h = ChildWindowFromPointEx(hwnd, pt, CWP_SKIPINVISIBLE | CWP_SKIPTRANSPARENT);
            if (h && h != hwnd && !IsWindowEnabled(h)) {
                SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_NO));
                return TRUE;
            }
        }
        break;

    case WM_SETFOCUS:                        /* en el inicio, el foco siempre va al campo del nombre */
        if (g.pantalla == PANT_INICIO && ui.hEditNombre && IsWindowVisible(ui.hEditNombre)) {
            SetFocus(ui.hEditNombre);
            return 0;
        }
        break;

    case WM_SETTINGCHANGE:                   /* el usuario cambió entre modo claro y oscuro */
        if (lParam && Cad_IgualSinMayus((LPCWSTR)lParam, L"ImmersiveColorSet") && Ui_LeerTema())
            Ui_AplicarTema(hwnd);
        break;

    case WM_DPICHANGED:
        Ui_AjustarDpi(hwnd, HIWORD(wParam), (const RECT *)lParam);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Ui_Pintar(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DRAWITEM:
        Ui_DibujarBoton((const DRAWITEMSTRUCT *)lParam);
        return TRUE;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        return (LRESULT)Ui_ColorEdit((HDC)wParam);

    case WM_LBUTTONDOWN:
        SetFocus(hwnd);                          /* clic en el fondo: suelta el campo de texto */
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam), cod = HIWORD(wParam);
        if (cod == EN_SETFOCUS || cod == EN_KILLFOCUS) { InvalidateRect(hwnd, NULL, FALSE); return 0; }
        switch (id) {
        case IDOK: {                             /* Enter */
            HWND f = GetFocus();
            WCHAR clase[16] = L"";
            if (f && GetParent(f) == hwnd) GetClassNameW(f, clase, 16);
            if (Cad_IgualSinMayus(clase, L"Button")) {
                /* Los botones owner-draw no son "pushbutton" para el diálogo: se avisa directo */
                if (IsWindowEnabled(f) && IsWindowVisible(f))
                    SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(f), BN_CLICKED), (LPARAM)f);
            } else if (g.pantalla == PANT_INICIO) Inicio_Empezar();
            return 0;
        }
        case IDC_EMPEZAR:
            if (g.pantalla == PANT_INICIO) Inicio_Empezar();
            return 0;
        }
        break;
    }

    case WM_DESTROY:
        Ui_Liberar();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE prev, PWSTR cmd, int mostrar)
{
    (void)prev;
    (void)cmd;
    /* Una sola copia abierta (comparten progreso y manifiesto) */
    HANDLE mutex = CreateMutexW(NULL, FALSE, APP_MUTEX);
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND otra = FindWindowW(APP_CLASE, NULL);
        if (otra) { ShowWindow(otra, SW_RESTORE); SetForegroundWindow(otra); }
        CloseHandle(mutex);
        return 0;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);
    g.hInst = hInst;
    g.limpiezaPendientes = -1;
    Ui_CargarFuentesEmpotradas(hInst);

    if (!App_InitCarpetas()) {
        MessageBoxW(NULL, L"no pude preparar la carpeta de trabajo en %LOCALAPPDATA%.", APP_TITULO, MB_ICONINFORMATION);
        return 1;
    }
    g.pantalla = PANT_INICIO;

    ui.icono = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                 GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
    ui.iconoChico = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                      GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = VentanaProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = ui.icono;
    wc.hIconSm = ui.iconoChico;
    wc.lpszClassName = APP_CLASE;
    if (!RegisterClassExW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, APP_CLASE, APP_TITULO, ESTILO_VENTANA, CW_USEDEFAULT, CW_USEDEFAULT,
                                900, 640, NULL, NULL, hInst, NULL);
    if (!hwnd) return 1;
    Ui_AplicarTema(hwnd);
    Ui_AjustarDpi(hwnd, 0, NULL);
    Ui_Distribuir();
    ShowWindow(hwnd, mostrar);
    UpdateWindow(hwnd);
    SetFocus(ui.hEditNombre);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (IsDialogMessageW(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return (int)msg.wParam;
}

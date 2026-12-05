/* main.c - Punto de entrada, ventana principal y flujo del juego */
#include "app.h"
#include "contenido.h"

Juego g;
static Juego guardado;                     /* partida leída del progreso, en espera de "continuar" */

static const WCHAR *k_fallo[] = { T_FALLO1, T_FALLO2, T_FALLO3, T_FALLO4 };

/* ================= Utilidades del flujo ================= */

static void Refrescar(void)
{
    Ui_Distribuir();
    InvalidateRect(g.hwnd, NULL, FALSE);
}

static void Mensaje(TipoMensaje tipo, const WCHAR *t)
{
    g.tipoMsg = tipo;
    Cad_Copiar(g.mensaje, N(g.mensaje), t);
    InvalidateRect(g.hwnd, NULL, FALSE);
}

/* Frase al azar de una lista, sin repetir la anterior */
static const WCHAR *Frase(const WCHAR **lista, int n)
{
    static int anterior = -1;
    int i = (int)Azar((UINT)n);
    if (n > 1 && i == anterior) i = (i + 1) % n;
    anterior = i;
    return lista[i];
}

static int Pregunta(const WCHAR *t)
{
    return MessageBoxW(g.hwnd, t, APP_TITULO, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
}

static void Aviso(const WCHAR *t)
{
    MessageBoxW(g.hwnd, t, APP_TITULO, MB_OK | MB_ICONINFORMATION);
}

static void Guardar(void)
{
    static BOOL avisado = FALSE;
    if (g.pantalla == PANT_INICIO || !g.nombre[0]) return;
    if (!Progreso_Guardar(&g) && !avisado) {
        avisado = TRUE;
        Aviso(T_SIN_GUARDAR);
    }
}

/* Suma del tiempo activo de los puzzles 1..17 */
static DWORD TiempoTotal(const Juego *j)
{
    DWORD s = 0;
    for (int i = 1; i <= PUZ_META; i++) s += j->reg[i].seg;
    return s;
}

/* Control que debe tener el foco si no hay uno guardado */
static HWND FocoPorDefecto(void)
{
    if (g.pantalla == PANT_INICIO) return ui.hEditNombre;
    if (g.pantalla == PANT_PUZZLE)
        return g.resuelto ? ui.hBtnSiguiente : Puzzle_TieneClave(g.actual) ? ui.hEditClave : ui.hBtnRevisar;
    if (g.pantalla == PANT_RESULTADOS) return g.limpiezaPendientes >= 0 ? ui.hBtnSalir : ui.hBtnBonus;
    if (g.pantalla == PANT_BONUS) return ui.hBtnB[0];
    return g.hwnd;
}

/* ================= Proceso secreto (puzzle 13) =================
   La app abre una copia de sí misma con la línea de comandos "<exe>" --clave FARO. Muere con la app:
   está en un Job con KILL_ON_JOB_CLOSE y además espera el handle del padre (DD_PADRE). */

static HANDLE s_job, s_hijo;

static void Proceso_Init(void)
{
    s_job = CreateJobObjectW(NULL, NULL);
    if (!s_job) return;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info;
    ZeroMemory(&info, sizeof info);
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(s_job, JobObjectExtendedLimitInformation, &info, sizeof info)) {
        CloseHandle(s_job);
        s_job = NULL;
    }
}

static BOOL Proceso_Vivo(void)
{
    return s_hijo && WaitForSingleObject(s_hijo, 0) == WAIT_TIMEOUT;
}

static void Proceso_Lanzar(void)
{
    WCHAR exe[RUTA], linea[RUTA + 64], valor[32];
    HANDLE padre = NULL;
    if (Proceso_Vivo()) return;
    if (s_hijo) { CloseHandle(s_hijo); s_hijo = NULL; }
    DWORD n = GetModuleFileNameW(NULL, exe, N(exe));
    if (!n || n >= N(exe)) return;
    StringCchPrintfW(linea, N(linea), L"\"%ls\" --clave %ls", exe, CLAVE_PROCESO);
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &padre, SYNCHRONIZE, TRUE, 0))
        padre = NULL;
    if (padre) {
        StringCchPrintfW(valor, N(valor), L"%lu", (unsigned long)(ULONG_PTR)padre);
        SetEnvironmentVariableW(L"DD_PADRE", valor);
    }
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof si);
    ZeroMemory(&pi, sizeof pi);
    si.cb = sizeof si;
    si.dwFlags = STARTF_FORCEOFFFEEDBACK;      /* sin cursor de "trabajando en segundo plano" */
    if (CreateProcessW(exe, linea, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) {
        if (s_job) AssignProcessToJobObject(s_job, pi.hProcess);   /* si falla, el hijo vigila al padre */
        ResumeThread(pi.hThread);
        CloseHandle(pi.hThread);
        s_hijo = pi.hProcess;
    }
    SetEnvironmentVariableW(L"DD_PADRE", NULL);
    if (padre) CloseHandle(padre);
}

/* El proceso hijo: no crea ventanas; espera a que la app principal termine */
static int ModoHijo(void)
{
    WCHAR valor[32];
    DWORD n = GetEnvironmentVariableW(L"DD_PADRE", valor, N(valor));
    if (n && n < N(valor)) {
        HANDLE padre = (HANDLE)(ULONG_PTR)wcstoul(valor, NULL, 10);
        if (padre && WaitForSingleObject(padre, INFINITE) != WAIT_FAILED) return 0;
    }
    for (;;) Sleep(60000);                     /* sin padre conocido: el Job lo termina */
}

/* ================= Retos ================= */

static void Reto_Entrar(int id)
{
    g.pantalla = PANT_PUZZLE;
    g.actual = id;
    g.resuelto = g.reg[id].estado != EST_PENDIENTE;
    g.msAcum = (ULONGLONG)g.reg[id].seg * 1000;
    g.ultimoTick = GetTickCount64();
    g.tipoMsg = MSG_NINGUNO;
    g.mensaje[0] = 0;
    SetWindowTextW(ui.hEditClave, L"");
    if (id == 13) Proceso_Lanzar();            /* si lo cerraron desde el Administrador, vuelve */
    g.preparado = Puzzle_Preparar(id);
    if (!g.preparado) { g.tipoMsg = MSG_INFO; Cad_Copiar(g.mensaje, N(g.mensaje), T_SIN_ARCHIVOS); }
    Guardar();
    Refrescar();
    SetFocus(FocoPorDefecto());
}

static void Ir_Resultados(void)
{
    g.pantalla = PANT_RESULTADOS;
    g.resuelto = FALSE;
    Resultado_Guardar(&g, g.rutaResultado, N(g.rutaResultado));
    Guardar();
    Refrescar();
    SetFocus(FocoPorDefecto());
}

/* Lista de bonus (desde resultados o al salir de un bonus) */
static void Bonus_Lista(void)
{
    g.pantalla = PANT_BONUS;
    g.resuelto = FALSE;
    g.tipoMsg = MSG_NINGUNO;
    g.mensaje[0] = 0;
    Guardar();
    Refrescar();
    SetFocus(FocoPorDefecto());
}

/* "volver": de un bonus a la lista; de la lista a resultados */
static void Volver(void)
{
    if (g.pantalla == PANT_BONUS) Ir_Resultados();
    else if (g.pantalla == PANT_PUZZLE && g.actual >= PUZ_B1) Bonus_Lista();
}

/* "terminar y limpiar": guarda el resultado y borra solo lo que creó la app */
static void Terminar_Limpiar(void)
{
    if (g.pantalla != PANT_RESULTADOS || g.limpiezaPendientes >= 0) return;
    if (Pregunta(T_CONFIRMA_TERMINAR) != IDYES) return;
    Resultado_Guardar(&g, g.rutaResultado, N(g.rutaResultado));
    g.limpiezaPendientes = Limpieza_Ejecutar();
    g.limpio = TRUE;
    Guardar();
    Refrescar();
    SetFocus(ui.hBtnSalir);
}

static void Reto_Acierto(Estado estado)
{
    g.reg[g.actual].seg = (DWORD)(g.msAcum / 1000);
    g.reg[g.actual].estado = estado;
    g.resuelto = TRUE;
    g.tipoMsg = MSG_NINGUNO;
    if (g.actual == PUZ_META) {
        GetLocalTime(&g.fin);
        g.hayFin = TRUE;
        Ir_Resultados();
        return;
    }
    if (g.actual >= PUZ_B1) Resultado_Guardar(&g, g.rutaResultado, N(g.rutaResultado));  /* incluye el bonus */
    Guardar();
    Refrescar();
    SetFocus(ui.hBtnSiguiente);
}

static void Reto_Comprobar(void)
{
    WCHAR t[128];
    if (g.pantalla != PANT_PUZZLE || g.resuelto) return;
    GetWindowTextW(ui.hEditClave, t, N(t));
    Cad_Recortar(t);
    if (!t[0]) { Mensaje(MSG_INFO, T_ESCRIBE_ALGO); SetFocus(ui.hEditClave); return; }
    if (Puzzle_Comprobar(t)) { Reto_Acierto(EST_RESUELTO); return; }
    g.reg[g.actual].fallos++;
    Mensaje(MSG_CASI, Frase(k_fallo, N(k_fallo)));
    SendMessageW(ui.hEditClave, EM_SETSEL, 0, -1);
    SetFocus(ui.hEditClave);
    Guardar();
}

/* Puzzle 11: revisa los nombres de las fotos */
static void Reto_Revisar(void)
{
    WCHAR msg[300];
    if (g.pantalla != PANT_PUZZLE || g.resuelto || Puzzle_TieneClave(g.actual)) return;
    if (Puzzle_Revisar11(msg, N(msg))) { Reto_Acierto(EST_RESUELTO); return; }
    g.reg[g.actual].fallos++;
    Mensaje(MSG_CASI, msg);
    Guardar();
}

static void Reto_Pista(int n)
{
    if (g.pantalla != PANT_PUZZLE || g.resuelto) return;
    DWORD umbral = n == 1 ? PISTA1_SEG : PISTA2_SEG;
    if (g.reg[g.actual].seg < umbral) return;
    g.reg[g.actual].pistas |= (1 << (n - 1));
    Guardar();
    Refrescar();
    SetFocus(FocoPorDefecto());
}

static void Reto_Siguiente(void)
{
    if (!g.resuelto) return;
    if (g.actual >= PUZ_B1) Bonus_Lista();
    else if (g.actual < PUZ_META) Reto_Entrar(g.actual + 1);
    else Ir_Resultados();
}

#ifdef DEV
/* F9 en DEV (y luego el modo maestro): el puzzle queda como saltado y da la letra */
static void Reto_Saltar(void)
{
    if (g.pantalla != PANT_PUZZLE || g.resuelto) return;
    Reto_Acierto(EST_SALTADO);
}
#endif

static void AbrirCaso(void)
{
    if (!Caso_Asegurar(&g)) { Aviso(T_SIN_CARPETA); return; }
    INT_PTR r = (INT_PTR)ShellExecuteW(g.hwnd, L"open", g.caso, NULL, NULL, SW_SHOWNORMAL);
    if (r <= 32) {
        WCHAR t[RUTA + 96];
        StringCchPrintfW(t, N(t), T_NO_ABRE, g.caso);
        Aviso(t);
    }
}

/* ================= Inicio y partidas ================= */

static void Partida_Nueva(void)
{
    HINSTANCE hInst = g.hInst;
    HWND hwnd = g.hwnd;
    WCHAR nombre[32], archivo[32];
    Cad_Copiar(nombre, N(nombre), g.nombre);
    Cad_Copiar(archivo, N(archivo), g.archivo);
    ZeroMemory(&g, sizeof g);
    g.hInst = hInst;
    g.hwnd = hwnd;
    g.limpiezaPendientes = -1;
    Cad_Copiar(g.nombre, N(g.nombre), nombre);
    Cad_Copiar(g.archivo, N(g.archivo), archivo);
    Juego_NuevosDatos(&g);
    GetLocalTime(&g.inicio);
    if (!Caso_Crear(&g)) {
        Aviso(T_SIN_CARPETA);
        g.pantalla = PANT_INICIO;
        g.nombre[0] = 0;
        Refrescar();
        return;
    }
    Reto_Entrar(1);
}

/* Borra lo de una partida anterior (solo lo que la app creó) y empieza otra */
static void Partida_Reiniciar(void)
{
    Limpieza_Ejecutar();
    Progreso_Borrar();
    Partida_Nueva();
}

static void Partida_Continuar(void)
{
    HINSTANCE hInst = g.hInst;
    HWND hwnd = g.hwnd;
    g = guardado;
    g.hInst = hInst;
    g.hwnd = hwnd;
    g.limpiezaPendientes = -1;
    if (g.pantalla == PANT_PUZZLE) {
        if (!Caso_Asegurar(&g)) { Aviso(T_SIN_CARPETA); g.pantalla = PANT_INICIO; Refrescar(); return; }
        Reto_Entrar(g.actual);
    } else if (g.pantalla == PANT_RESULTADOS) {
        Ir_Resultados();
    } else {
        Guardar(); Refrescar(); SetFocus(FocoPorDefecto());
    }
}

static void AvisoNombre(void)
{
    EDITBALLOONTIP bt = { sizeof bt, T_FALTA_NOMBRE_T, T_FALTA_NOMBRE, TTI_INFO };
    SendMessageW(ui.hEditNombre, EM_SHOWBALLOONTIP, 0, (LPARAM)&bt);
    SetFocus(ui.hEditNombre);
}

/* "empezar": valida el nombre y busca si ya tiene una partida guardada */
static void Inicio_Empezar(void)
{
    WCHAR nombre[64], archivo[32];
    GetWindowTextW(ui.hEditNombre, nombre, N(nombre));
    for (WCHAR *p = nombre; *p; p++) if (*p == L'*' || *p == L'|' || *p == L'=') *p = L' ';
    Cad_Recortar(nombre);
    if (wcslen(nombre) < 2 || wcslen(nombre) > 30 || !NombreParaArchivo(nombre, archivo, N(archivo))) {
        AvisoNombre();
        return;
    }
    Cad_Copiar(g.nombre, N(g.nombre), nombre);
    Cad_Copiar(g.archivo, N(g.archivo), archivo);
    Progreso_Rutas(archivo);

    guardado.hInst = g.hInst;
    guardado.hwnd = g.hwnd;
    EstadoProgreso e = Progreso_Cargar(&guardado);
    if (e == PRG_OK) {
        g.hayPartida = TRUE;
        g.partidaPuzzle = guardado.pantalla == PANT_RESULTADOS ? -2 :
                          guardado.pantalla == PANT_BONUS ? -3 : guardado.actual;
        g.partidaSeg = TiempoTotal(&guardado);
        Refrescar();
        SetFocus(ui.hBtnContinuar);
    } else if (e == PRG_CORRUPTO) {
        if (Pregunta(T_CORRUPTO) == IDYES) Partida_Reiniciar();
        else SetFocus(ui.hEditNombre);
    } else {
        Partida_Reiniciar();                   /* limpia restos de un manifiesto huérfano */
    }
}

/* ================= Tiempo ================= */

/* Tiempo activo: corre con el puzzle en pantalla (aunque la ventana esté atrás o minimizada).
   Cada tic suma como máximo 5 s, para que una suspensión de la PC no lo infle. */
static void Tic(void)
{
    static int cuenta = 0;
    ULONGLONG ahora = GetTickCount64();
    ULONGLONG paso = ahora - g.ultimoTick;
    g.ultimoTick = ahora;
    if (g.pantalla != PANT_PUZZLE || g.resuelto) return;
    if (paso > 5000) paso = 5000;
    g.msAcum += paso;
    DWORD seg = (DWORD)(g.msAcum / 1000);
    if (seg != g.reg[g.actual].seg) {
        g.reg[g.actual].seg = seg;
        Ui_RepintarTiempo();
    }
    if (g.actual == 13 && seg % 5 == 0) Proceso_Lanzar();
    if (++cuenta >= 30) { cuenta = 0; Guardar(); }
}

/* ================= Ventana principal ================= */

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

    case WM_SETTINGCHANGE:                   /* el usuario cambió entre modo claro y oscuro */
        if (lParam && Cad_IgualSinMayus((LPCWSTR)lParam, L"ImmersiveColorSet") && Ui_LeerTema())
            Ui_AplicarTema(hwnd);
        break;

    case WM_DPICHANGED:
        Ui_AjustarDpi(hwnd, HIWORD(wParam), (const RECT *)lParam);
        return 0;

    case WM_TIMER:
        if (wParam == ID_TIMER) Tic();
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
        if (cod == EN_CHANGE) {
            if (id == IDC_NOMBRE && g.hayPartida) { g.hayPartida = FALSE; Refrescar(); }
            return 0;
        }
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
            else if (g.pantalla == PANT_PUZZLE) {
                if (Puzzle_TieneClave(g.actual)) Reto_Comprobar();
                else Reto_Revisar();
            }
            return 0;
        }
        case IDC_EMPEZAR:   if (g.pantalla == PANT_INICIO) Inicio_Empezar(); return 0;
        case IDC_CONTINUAR: if (g.pantalla == PANT_INICIO && g.hayPartida) Partida_Continuar(); return 0;
        case IDC_NUEVO:
            if (g.pantalla == PANT_INICIO && g.hayPartida && Pregunta(T_CONFIRMA_NUEVO) == IDYES) Partida_Reiniciar();
            return 0;
        case IDC_COMPROBAR: Reto_Comprobar(); return 0;
        case IDC_REVISAR:   Reto_Revisar(); return 0;
        case IDC_ABRIR:     AbrirCaso(); return 0;
        case IDC_PISTA1:    Reto_Pista(1); return 0;
        case IDC_PISTA2:    Reto_Pista(2); return 0;
        case IDC_SIGUIENTE: Reto_Siguiente(); return 0;
        case IDC_TERMINAR:  Terminar_Limpiar(); return 0;
        case IDC_SALIR:     PostMessageW(hwnd, WM_CLOSE, 0, 0); return 0;
        case IDC_BONUS:     if (g.pantalla == PANT_RESULTADOS) Bonus_Lista(); return 0;
        case IDC_VOLVER:    Volver(); return 0;
        case IDC_B1: case IDC_B2: case IDC_B3: case IDC_B4:
            if (g.pantalla == PANT_BONUS) Reto_Entrar(PUZ_B1 + (id - IDC_B1));
            return 0;
        }
        break;
    }

    case WM_CLOSE:
        Guardar();                               /* cerrar NO limpia: se sigue otro día */
        DestroyWindow(hwnd);
        return 0;

    case WM_ENDSESSION:
        if (wParam) Guardar();
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, ID_TIMER);
        Ui_Liberar();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* Atajos globales antes de IsDialogMessage. DEV: F9 salta el puzzle en pantalla. */
static BOOL PreTraducir(const MSG *m)
{
    if (m->message != WM_KEYDOWN) return FALSE;
    if (m->hwnd != g.hwnd && !IsChild(g.hwnd, m->hwnd)) return FALSE;
#ifdef DEV
    if (m->wParam == VK_F9) { Reto_Saltar(); return TRUE; }
#endif
    return FALSE;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE prev, PWSTR cmd, int mostrar)
{
    (void)prev;
    if (cmd && wcsstr(cmd, L"--clave")) return ModoHijo();   /* proceso secreto del puzzle 13 */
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
    Proceso_Init();
    Proceso_Lanzar();                          /* el proceso existe desde que se abre la app */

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
    g.ultimoTick = GetTickCount64();
    SetTimer(hwnd, ID_TIMER, 1000, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (PreTraducir(&msg)) continue;
        if (IsDialogMessageW(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    if (s_hijo) { TerminateProcess(s_hijo, 0); CloseHandle(s_hijo); }
    if (s_job) CloseHandle(s_job);
    if (mutex) CloseHandle(mutex);
    return (int)msg.wParam;
}

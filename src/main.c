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
   La app abre una copia de sí misma con la línea de comandos "<exe>" --clave <palabra de la partida>.
   Existe desde que el alumno entra a su partida y cambia si cambia la partida. Muere con la app:
   está en un Job con KILL_ON_JOB_CLOSE y además espera el handle del padre (DD_PADRE). */

static HANDLE s_job, s_hijo;
static WCHAR  s_claveHijo[16];                 /* con qué palabra se lanzó el hijo vivo */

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
    if (!g.d.clave[13][0]) return;
    if (Proceso_Vivo()) {
        if (!wcscmp(s_claveHijo, g.d.clave[13])) return;
        TerminateProcess(s_hijo, 0);           /* era de otra partida */
        WaitForSingleObject(s_hijo, 2000);
    }
    if (s_hijo) { CloseHandle(s_hijo); s_hijo = NULL; }
    DWORD n = GetModuleFileNameW(NULL, exe, N(exe));
    if (!n || n >= N(exe)) return;
    StringCchPrintfW(linea, N(linea), L"\"%ls\" --clave %ls", exe, g.d.clave[13]);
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
        Cad_Copiar(s_claveHijo, N(s_claveHijo), g.d.clave[13]);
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
    Proceso_Lanzar();                          /* si no existe, o es de otra partida, se lanza */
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

/* Modo maestro (y F9 en DEV): el puzzle queda como saltado y da la letra */
static void Reto_Saltar(void)
{
    if (g.pantalla != PANT_PUZZLE || g.resuelto) return;
    Reto_Acierto(EST_SALTADO);
}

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

/* ================= Modo maestro (Ctrl+Shift+M) ================= */

enum { M_NADA, M_SALTAR, M_REINICIAR };    /* lo que se hace al cerrar el diálogo */

static BOOL HayAlumno(void) { return g.pantalla != PANT_INICIO && g.nombre[0]; }
static BOOL PuedeSaltar(void) { return g.pantalla == PANT_PUZZLE && !g.resuelto; }

static BOOL CALLBACK FuenteHijo(HWND h, LPARAM l)
{
    (void)l;
    int id = GetDlgCtrlID(h);
    SendMessageW(h, WM_SETFONT, (WPARAM)(id == IDC_M_CLAVE || id == IDC_M_INFO ? ui.fDlgB : ui.fDlg), TRUE);
    return TRUE;
}

/* Estilo RainBW común: fuentes, botones owner-draw, ícono y barra de título según el tema */
static void Dialogo_Preparar(HWND d, const int *botones, const WCHAR *const *textos, int n)
{
    EnumChildWindows(d, FuenteHijo, 0);
    for (int i = 0; i < n; i++) {
        HWND b = GetDlgItem(d, botones[i]);
        SetWindowTextW(b, textos[i]);
        Ui_PrepararBoton(b, FALSE);
    }
    SetWindowTextW(d, T_M_TITULO);
    if (ui.iconoChico) SendMessageW(d, WM_SETICON, ICON_SMALL, (LPARAM)ui.iconoChico);
    Ui_AplicarTema(d);
}

/* Colores y botones de los diálogos (mismo estilo que Busca la Llave) */
static INT_PTR Dialogo_Colores(UINT m, WPARAM w, LPARAM l, BOOL *hecho)
{
    *hecho = TRUE;
    switch (m) {
    case WM_DRAWITEM:       Ui_DibujarBoton((const DRAWITEMSTRUCT *)l); return TRUE;
    case WM_CTLCOLORDLG:    return (INT_PTR)ui.brFondo;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:   return (INT_PTR)Ui_ColorEdit((HDC)w);
    }
    *hecho = FALSE;
    return FALSE;
}

static INT_PTR CALLBACK PinProc(HWND d, UINT m, WPARAM w, LPARAM l)
{
    BOOL hecho;
    INT_PTR r = Dialogo_Colores(m, w, l, &hecho);
    if (hecho) return r;
    switch (m) {
    case WM_INITDIALOG: {
        static const int ids[2] = { IDOK, IDCANCEL };
        static const WCHAR *const txt[2] = { T_PIN_ENTRAR, T_PIN_CANCELAR };
        Dialogo_Preparar(d, ids, txt, 2);
        SetDlgItemTextW(d, IDC_PIN_ETIQ, T_PIN_ETIQ);
        SendDlgItemMessageW(d, IDC_PIN_EDIT, EM_SETLIMITTEXT, 16, 0);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDOK) {
            WCHAR pin[32];
            GetDlgItemTextW(d, IDC_PIN_EDIT, pin, N(pin));
            Cad_Recortar(pin);
            if (Cad_IgualSinMayus(pin, PIN_MAESTRO)) { EndDialog(d, 1); return TRUE; }
            SetDlgItemTextW(d, IDC_PIN_MSG, T_PIN_MAL);
            SetDlgItemTextW(d, IDC_PIN_EDIT, L"");
            SetFocus(GetDlgItem(d, IDC_PIN_EDIT));
            return TRUE;
        }
        if (LOWORD(w) == IDCANCEL) { EndDialog(d, 0); return TRUE; }
        break;
    }
    return FALSE;
}

/* Tabla de los 21 retos: # · puzzle · tiempo · pistas · fallos · estado */
static void Maestro_Llenar(HWND lv)
{
    static const WCHAR *const cab[6] = { L"#", T_COL_PUZZLE, T_COL_TIEMPO, T_COL_PISTAS, T_COL_FALLOS, T_COL_ESTADO };
    static const int ancho[6] = { 8, 36, 14, 13, 13, 16 };   /* porcentaje del ancho */
    RECT rc;
    GetClientRect(lv, &rc);
    int util = rc.right - GetSystemMetrics(SM_CXVSCROLL);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(lv, ui.t.fondo);
    ListView_SetTextBkColor(lv, ui.t.fondo);
    ListView_SetTextColor(lv, ui.t.texto);
    for (int c = 0; c < 6; c++) {
        LVCOLUMNW col = { LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM, 0, util * ancho[c] / 100, (LPWSTR)cab[c], 0, c, 0, 0, 0, 0, 0 };
        ListView_InsertColumn(lv, c, &col);
    }
    for (int id = 1; id <= NUM_RETOS; id++) {
        const Registro *r = &g.reg[id];
        WCHAR v[6][64];
        if (id >= PUZ_B1) StringCchPrintfW(v[0], 64, T_BONUS_NUM, id - PUZ_B1 + 1);
        else StringCchPrintfW(v[0], 64, L"%d", id);
        Cad_Copiar(v[1], 64, Puzzle_Titulo(id));
        FormatoTiempo(r->seg, v[2], 64);
        StringCchPrintfW(v[3], 64, L"%d", ((r->pistas & 1) ? 1 : 0) + ((r->pistas & 2) ? 1 : 0));
        StringCchPrintfW(v[4], 64, L"%d", r->fallos);
        Cad_Copiar(v[5], 64, r->estado == EST_RESUELTO ? T_EST_RESUELTO : r->estado == EST_SALTADO ? T_BONUS_SALTADO : T_PENDIENTE);
        LVITEMW it;
        ZeroMemory(&it, sizeof it);
        it.mask = LVIF_TEXT;
        it.iItem = id - 1;
        it.pszText = v[0];
        int fila = ListView_InsertItem(lv, &it);
        for (int c = 1; c < 6; c++) ListView_SetItemText(lv, fila, c, v[c]);
    }
    if (g.actual >= 1) {                       /* marca el reto actual */
        ListView_SetItemState(lv, g.actual - 1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(lv, g.actual - 1, FALSE);
    }
}

static void Maestro_VerClave(HWND d)
{
    WCHAR clave[200], quien[16], t[300];
    if (g.actual == 11) {
        Puzzle_Mapeo11(clave, N(clave));
        StringCchPrintfW(t, N(t), T_M_MAPEO_FMT, clave);
    } else {
        Puzzle_ClaveMostrable(g.actual, clave, N(clave));
        if (g.actual >= PUZ_B1) StringCchPrintfW(quien, N(quien), T_BONUS_NUM, g.actual - PUZ_B1 + 1);
        else if (g.actual == PUZ_META) Cad_Copiar(quien, N(quien), Puzzle_Titulo(PUZ_META));
        else StringCchPrintfW(quien, N(quien), L"%d", g.actual);
        StringCchPrintfW(t, N(t), T_M_CLAVE_FMT, quien, clave);
    }
    SetDlgItemTextW(d, IDC_M_CLAVE, t);
}

static INT_PTR CALLBACK MaestroProc(HWND d, UINT m, WPARAM w, LPARAM l)
{
    BOOL hecho;
    INT_PTR r = Dialogo_Colores(m, w, l, &hecho);
    if (hecho) return r;
    switch (m) {
    case WM_INITDIALOG: {
        static const int ids[4] = { IDC_M_SALTAR, IDC_M_VER, IDC_M_REINICIAR, IDCANCEL };
        static const WCHAR *const txt[4] = { T_M_SALTAR, T_M_VER, T_M_REINICIAR, T_M_CERRAR };
        Dialogo_Preparar(d, ids, txt, 4);
        WCHAR donde[64], info[160];
        if (!HayAlumno()) {
            Cad_Copiar(info, N(info), T_M_SIN_ALUMNO);
        } else {
            if (g.pantalla == PANT_RESULTADOS) Cad_Copiar(donde, N(donde), T_M_EN_RES);
            else if (g.pantalla == PANT_BONUS) Cad_Copiar(donde, N(donde), T_M_EN_LISTA);
            else if (g.actual == PUZ_META) Cad_Copiar(donde, N(donde), T_M_EN_META);
            else if (g.actual >= PUZ_B1) StringCchPrintfW(donde, N(donde), T_M_EN_BONUS_FMT, g.actual - PUZ_B1 + 1);
            else StringCchPrintfW(donde, N(donde), T_M_EN_PUZZLE, g.actual);
            StringCchPrintfW(info, N(info), T_M_INFO_FMT, g.nombre, donde);
            Maestro_Llenar(GetDlgItem(d, IDC_M_LISTA));
        }
        SetDlgItemTextW(d, IDC_M_INFO, info);
        EnableWindow(GetDlgItem(d, IDC_M_LISTA), HayAlumno());
        EnableWindow(GetDlgItem(d, IDC_M_SALTAR), HayAlumno() && PuedeSaltar());
        EnableWindow(GetDlgItem(d, IDC_M_VER), HayAlumno() && g.pantalla == PANT_PUZZLE);
        EnableWindow(GetDlgItem(d, IDC_M_REINICIAR), HayAlumno());
        (void)l;
        SetFocus(GetDlgItem(d, IDCANCEL));
        return FALSE;                          /* el foco ya se puso */
    }
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case IDC_M_SALTAR:
            if (HayAlumno() && PuedeSaltar()) EndDialog(d, M_SALTAR);
            return TRUE;
        case IDC_M_VER:
            if (HayAlumno() && g.pantalla == PANT_PUZZLE) Maestro_VerClave(d);
            return TRUE;
        case IDC_M_REINICIAR: {
            WCHAR t[200];
            if (!HayAlumno()) return TRUE;
            StringCchPrintfW(t, N(t), T_M_CONFIRMA_FMT, g.nombre);
            if (MessageBoxW(d, t, T_M_TITULO, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES)
                EndDialog(d, M_REINICIAR);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(d, M_NADA);
            return TRUE;
        }
        break;
    case WM_NOTIFY: {
        /* El reto actual (fila seleccionada) va invertido, no con el gris del sistema */
        NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *)l;
        if (cd->nmcd.hdr.idFrom != IDC_M_LISTA || cd->nmcd.hdr.code != NM_CUSTOMDRAW) break;
        LRESULT res = CDRF_DODEFAULT;
        if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) res = CDRF_NOTIFYITEMDRAW;
        else if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
            BOOL sel = ListView_GetItemState(cd->nmcd.hdr.hwndFrom, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) != 0;
            cd->nmcd.uItemState &= ~(UINT)(CDIS_SELECTED | CDIS_FOCUS);
            cd->clrText = sel ? ui.t.fondo : ui.t.texto;
            cd->clrTextBk = sel ? ui.t.texto : ui.t.fondo;
        }
        SetWindowLongPtrW(d, DWLP_MSGRESULT, res);
        return TRUE;
    }
    }
    return FALSE;
}

/* Reiniciar alumno: borra lo que creó la app y su avance, y vuelve al inicio */
static void Alumno_Reiniciar(void)
{
    HINSTANCE hInst = g.hInst;
    HWND hwnd = g.hwnd;
    Limpieza_Ejecutar();
    Progreso_Borrar();
    ZeroMemory(&g, sizeof g);
    g.hInst = hInst;
    g.hwnd = hwnd;
    g.limpiezaPendientes = -1;
    g.pantalla = PANT_INICIO;
    SetWindowTextW(ui.hEditNombre, L"");
    Refrescar();
    SetFocus(ui.hEditNombre);
}

static void AbrirModoMaestro(void)
{
    if (DialogBoxParamW(g.hInst, MAKEINTRESOURCEW(IDD_PIN), g.hwnd, PinProc, 0) != 1) return;
    INT_PTR r = DialogBoxParamW(g.hInst, MAKEINTRESOURCEW(IDD_MAESTRO), g.hwnd, MaestroProc, 0);
    if (r == M_SALTAR) Reto_Saltar();
    else if (r == M_REINICIAR) Alumno_Reiniciar();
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
    BOOL ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0, alt = GetKeyState(VK_MENU) < 0;
    if (ctrl && shift && !alt && m->wParam == 'M') { AbrirModoMaestro(); return TRUE; }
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
        MessageBoxW(NULL, T_SIN_DATOS, APP_TITULO, MB_ICONINFORMATION);
        return 1;
    }
    g.pantalla = PANT_INICIO;
    Proceso_Init();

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

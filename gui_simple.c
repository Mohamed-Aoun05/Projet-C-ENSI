/*
 * Interface graphique SIMPLE du Controleur de Temperature.
 * Utilise seulement des controles standards (texte, boutons, listes).
 * Toute la logique est reprise de main.c.
 *
 * Compilation :  gcc -o controleur_gui.exe gui_simple.c -mwindows -lgdi32
 * (compiler uniquement gui_simple.c, il inclut main.c lui-meme)
 */

#define GUI_MODE
#include "main.c"
#include <windows.h>

#define ID_SAVE   110
#define ID_START  111
#define ID_REPORT 112
#define ID_CHK    113
#define ID_TIMER  1

static Config cfg;
static Stats stats;
static Actionneur act = ACT_AUCUN;
static float temp;
static int running = 0;

static HWND hwnd_main, btn_start, chk_fixe, ed_fixe;
static HWND ed[6];                         /* les 6 champs de configuration */
static HWND lbl_temp, lbl_etat, lbl_act, lbl_stats, lst;

/* Cree un controle (texte, bouton, champ...) dans la fenetre */
static HWND creer(const char *classe, const char *texte, DWORD style,
                  int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowA(classe, texte, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, hwnd_main, (HMENU)(INT_PTR)id,
                           GetModuleHandle(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

/* Lit un nombre dans un champ (accepte la virgule : 24,5) */
static float lire_champ(HWND h)
{
    char b[64], *p;
    GetWindowTextA(h, b, sizeof b);
    for (p = b; *p; p++)
        if (*p == ',') *p = '.';
    return (float)atof(b);
}

/* Affiche la configuration dans les champs */
static void config_vers_champs(void)
{
    char b[32];
    snprintf(b, sizeof b, "%.2f", cfg.seuil_min);      SetWindowTextA(ed[0], b);
    snprintf(b, sizeof b, "%.2f", cfg.seuil_max);      SetWindowTextA(ed[1], b);
    snprintf(b, sizeof b, "%d", cfg.intervalle_mesure); SetWindowTextA(ed[2], b);
    snprintf(b, sizeof b, "%.2f", cfg.ecart_niveau2);  SetWindowTextA(ed[3], b);
    snprintf(b, sizeof b, "%.2f", cfg.ecart_niveau3);  SetWindowTextA(ed[4], b);
    snprintf(b, sizeof b, "%d", cfg.nb_consecutif);    SetWindowTextA(ed[5], b);
}

/* Met a jour le texte des statistiques */
static void maj_stats(void)
{
    char b[400];
    if (stats.nb_mesures == 0) {
        SetWindowTextA(lbl_stats, "Aucune mesure pour le moment.");
        return;
    }
    snprintf(b, sizeof b,
             "Mesures : %d\r\nMoyenne : %.2f C\r\nMinimum : %.2f C\r\nMaximum : %.2f C\r\n"
             "Alertes niveau 1 : %d\r\nAlertes niveau 2 : %d\r\nAlertes niveau 3 : %d\r\n"
             "Duree en alerte : %ld s",
             stats.nb_mesures, stats.somme / stats.nb_mesures, stats.min, stats.max,
             stats.nb_alertes[1], stats.nb_alertes[2], stats.nb_alertes[3],
             stats.duree_alerte);
    SetWindowTextA(lbl_stats, b);
}

/* Une mesure : meme logique que la fonction simuler() de main.c */
static void faire_mesure(void)
{
    static const char *etats[4] = { "Normal", "AVERTISSEMENT (niveau 1)",
                                    "ALERTE MODEREE (niveau 2)", "ALERTE CRITIQUE (niveau 3)" };
    char b[128], heure[16];
    int brut, confirme;
    int fixe = (SendMessageA(chk_fixe, BM_GETCHECK, 0, 0) == BST_CHECKED);
    float valeur_fixe = fixe ? lire_champ(ed_fixe) : 0.0f;

    temp = capteur_lire(temp, act, fixe, valeur_fixe);   /* capteur */
    brut = niveau_brut(&cfg, temp);                      /* comparaison aux seuils */

    if (brut > 0) stats.consecutifs++;                   /* alertes consecutives */
    else          stats.consecutifs = 0;

    if (brut == 3)                                                confirme = 3;
    else if (brut > 0 && stats.consecutifs >= cfg.nb_consecutif)  confirme = brut;
    else                                                          confirme = 0;

    act = decider_actionneur(&cfg, temp);                /* chauffage / ventilation */
    journaliser(temp, confirme, brut, stats.consecutifs, act);
    stats_ajouter(&stats, temp, confirme, cfg.intervalle_mesure);

    /* Affichage */
    snprintf(b, sizeof b, "Temperature : %.1f C", temp);
    SetWindowTextA(lbl_temp, b);

    if (confirme > 0)    snprintf(b, sizeof b, "Etat : %s", etats[confirme]);
    else if (brut > 0)   snprintf(b, sizeof b, "Etat : hors seuil (observation %d/%d)",
                                  stats.consecutifs, cfg.nb_consecutif);
    else                 snprintf(b, sizeof b, "Etat : %s", etats[0]);
    SetWindowTextA(lbl_etat, b);

    snprintf(b, sizeof b, "Actionneur : %s", nom_actionneur(act));
    SetWindowTextA(lbl_act, b);

    horodatage(heure, sizeof heure, "%H:%M:%S");
    snprintf(b, sizeof b, "%s   %.1f C   niveau %d", heure, temp, confirme);
    SendMessageA(lst, LB_INSERTSTRING, 0, (LPARAM)b);   /* ajoute en haut de la liste */
    if (SendMessageA(lst, LB_GETCOUNT, 0, 0) > 100)
        SendMessageA(lst, LB_DELETESTRING, 100, 0);

    maj_stats();
}

static void demarrer_arreter(void)
{
    if (!running) {
        if (stats.nb_mesures == 0) temp = (cfg.seuil_min + cfg.seuil_max) / 2.0f;
        running = 1;
        SetTimer(hwnd_main, ID_TIMER, (UINT)cfg.intervalle_mesure * 1000, NULL);
        SetWindowTextA(btn_start, "Arreter");
        faire_mesure();
    } else {
        running = 0;
        KillTimer(hwnd_main, ID_TIMER);
        SetWindowTextA(btn_start, "Demarrer");
    }
}

static void enregistrer_config(void)
{
    Config n = cfg;
    n.seuil_min        = lire_champ(ed[0]);
    n.seuil_max        = lire_champ(ed[1]);
    n.intervalle_mesure = (int)lire_champ(ed[2]);
    n.ecart_niveau2    = lire_champ(ed[3]);
    n.ecart_niveau3    = lire_champ(ed[4]);
    n.nb_consecutif    = (int)lire_champ(ed[5]);

    if (!config_valide(&n)) {
        MessageBoxA(hwnd_main, "Valeurs incoherentes (verifiez min < max, ecart 3 > ecart 2 > 0, ...).",
                    "Configuration", MB_ICONWARNING);
        return;
    }
    cfg = n;
    config_sauvegarder(&cfg);
    if (running) SetTimer(hwnd_main, ID_TIMER, (UINT)cfg.intervalle_mesure * 1000, NULL);
    MessageBoxA(hwnd_main, "Configuration enregistree.", "Configuration", MB_ICONINFORMATION);
}

static void creer_interface(void)
{
    static const char *noms[6] = { "Seuil min (C)", "Seuil max (C)", "Intervalle (s)",
                                   "Ecart niveau 2 (C)", "Ecart niveau 3 (C)",
                                   "Alertes consecutives" };
    int i;

    /* colonne de gauche : configuration */
    creer("STATIC", "CONFIGURATION", 0, 15, 10, 250, 20, 0);
    for (i = 0; i < 6; i++) {
        creer("STATIC", noms[i], 0, 15, 38 + i * 28, 140, 20, 0);
        ed[i] = creer("EDIT", "", WS_BORDER | ES_AUTOHSCROLL, 160, 35 + i * 28, 100, 22, 0);
    }
    creer("BUTTON", "Enregistrer la configuration", BS_PUSHBUTTON, 15, 210, 245, 28, ID_SAVE);

    chk_fixe = creer("BUTTON", "Valeur fixe (test)", BS_AUTOCHECKBOX, 15, 250, 140, 22, ID_CHK);
    ed_fixe  = creer("EDIT", "30", WS_BORDER | ES_AUTOHSCROLL, 160, 249, 100, 22, 0);

    btn_start = creer("BUTTON", "Demarrer", BS_PUSHBUTTON, 15, 285, 245, 36, ID_START);
    creer("BUTTON", "Generer le rapport journalier", BS_PUSHBUTTON, 15, 330, 245, 28, ID_REPORT);

    /* colonne de droite : resultats */
    lbl_temp  = creer("STATIC", "Temperature : --", 0, 290, 15, 295, 22, 0);
    lbl_etat  = creer("STATIC", "Etat : en attente", 0, 290, 42, 295, 22, 0);
    lbl_act   = creer("STATIC", "Actionneur : AUCUNE", 0, 290, 69, 295, 22, 0);
    lbl_stats = creer("STATIC", "", WS_BORDER, 290, 100, 295, 130, 0);
    lst       = creer("LISTBOX", "", WS_BORDER | WS_VSCROLL | LBS_NOSEL, 290, 240, 295, 118, 0);

    config_vers_champs();
    maj_stats();
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_CREATE:
        hwnd_main = h;
        creer_interface();
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == ID_SAVE)  enregistrer_config();
        if (LOWORD(w) == ID_START) demarrer_arreter();
        if (LOWORD(w) == ID_REPORT) {
            generer_rapport(&stats, &cfg);
            MessageBoxA(h, "Rapport genere dans rapport_journalier.txt",
                        "Rapport", MB_ICONINFORMATION);
        }
        return 0;
    case WM_TIMER:
        if (running) faire_mesure();
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show)
{
    WNDCLASSA wc;
    MSG msg;
    RECT r = { 0, 0, 600, 375 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    HWND h;
    (void)hp; (void)cmd;

    srand((unsigned)time(NULL));
    config_charger(&cfg);
    stats_init(&stats);

    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "CtrlTempSimple";
    RegisterClassA(&wc);

    AdjustWindowRect(&r, style, FALSE);
    h = CreateWindowA("CtrlTempSimple", "Controleur de Temperature", style,
                      CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                      NULL, NULL, hi, NULL);
    ShowWindow(h, show);
    UpdateWindow(h);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}

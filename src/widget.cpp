// Virtual Laptop Charger - global charger faker with switchable UI themes, WhatsApp support, and an
// over-the-air updater. Borderless per-pixel-translucent window rendered with GDI+.
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <windowsx.h>
#include <wininet.h>
#include <wincrypt.h>
#include <powrprof.h>
#include <string.h>
#include <stdio.h>
#include <gdiplus.h>
#include "shared.h"
using namespace Gdiplus;

#define APP_TITLE   L"Virtual Laptop Charger"
#define APP_VER     L"v6.8"
#define APP_VERNUM  60800               // 6.0.0  -> major*10000+minor*100+patch
#define CREDIT_TEXT L"Developed by Dr Ahmad Adel"
#define CREDIT_URL  L"https://www.facebook.com/AhmadAdelZ1/"
#define WA_PHONE    L"201000225717"
#define TASK_NAME   L"VirtualLaptopCharger"
#define WM_TRAY     (WM_APP + 1)
#define TIMER_TICK  1
#define IM_TOGGLE 2001
#define IM_AUTO 2002
#define IM_SHOW 2003
#define IM_FOLDER 2004
#define IM_QUIT 2005
#define IM_THEME0 2100   // theme ids IM_THEME0+index
#define IM_LANG0  2200   // language ids IM_LANG0+index

struct Theme {
    const wchar_t *name;
    Color pTop, pBot;       // panel gradient
    Color border; float borderW; int radius;
    int  softShadow;        // 0 = none
    bool hardShadow; int hardOff; Color hardCol;   // neubrutalism-style offset block
    bool sheen;
    Color onA, onB, offA, offB; Color glow;        // toggle gradients + glow (glow a=0 none)
    Color btnTop, btnBot, btnBorder, btnText; int btnRadius; bool btnHardShadow;
    Color textMain, textMuted, textReal, onText, linkCol, closeCol, titleCol;
    const wchar_t *fMain, *fBtn; bool bold;
};

static const Theme THEMES[] = {
  // 0 Flat (default)
  { L"Flat",
    Color(255,45,52,54), Color(255,45,52,54), Color(0,0,0,0),0.0f,4, 0,false,0,Color(0,0,0,0), false,
    Color(255,39,174,96),Color(255,39,174,96), Color(255,99,110,114),Color(255,99,110,114), Color(0,0,0,0),
    Color(255,99,110,114),Color(255,99,110,114),Color(0,0,0,0),Color(255,255,255,255),4,false,
    Color(255,236,240,241),Color(255,214,221,226),Color(255,214,221,226),Color(255,255,255,255),Color(255,116,185,255),Color(255,210,215,220),Color(255,236,240,241),
    L"Segoe UI",L"Segoe UI",true },
  // 1 Neubrutalism
  { L"Neubrutalism",
    Color(255,255,226,75), Color(255,255,226,75), Color(255,0,0,0),3.0f,8, 0,true,8,Color(255,0,0,0), false,
    Color(255,166,255,0),Color(255,166,255,0), Color(255,230,230,230),Color(255,230,230,230), Color(0,0,0,0),
    Color(255,255,255,255),Color(255,255,255,255),Color(255,0,0,0),Color(255,0,0,0),10,true,
    Color(255,20,20,20),Color(255,28,28,28),Color(255,28,28,28),Color(255,0,0,0),Color(255,20,20,200),Color(255,0,0,0),Color(255,0,0,0),
    L"Segoe UI Black",L"Segoe UI Semibold",true },
  // 2 Brutalist
  { L"Brutalist",
    Color(255,12,12,12), Color(255,12,12,12), Color(255,240,240,240),2.0f,0, 0,false,0,Color(0,0,0,0), false,
    Color(255,0,255,102),Color(255,0,255,102), Color(255,40,40,40),Color(255,40,40,40), Color(0,0,0,0),
    Color(255,12,12,12),Color(255,12,12,12),Color(255,240,240,240),Color(255,240,240,240),0,false,
    Color(255,240,240,240),Color(255,206,206,206),Color(255,206,206,206),Color(255,0,0,0),Color(255,0,255,102),Color(255,240,240,240),Color(255,240,240,240),
    L"Consolas",L"Consolas",true },
  // 3 Material
  { L"Material",
    Color(255,24,24,26), Color(255,18,18,20), Color(40,255,255,255),0.0f,10, 18,false,0,Color(0,0,0,0), false,
    Color(255,0,230,118),Color(255,0,190,100), Color(255,66,66,72),Color(255,48,48,54), Color(120,0,230,118),
    Color(255,46,46,52),Color(255,40,40,46),Color(50,255,255,255),Color(255,18,18,20),8,false,
    Color(255,240,240,244),Color(255,206,210,218),Color(255,202,206,214),Color(255,18,18,20),Color(255,0,230,170),Color(255,210,212,218),Color(255,0,230,118),
    L"Segoe UI",L"Segoe UI",true },
};
static const int NTHEMES = sizeof(THEMES)/sizeof(THEMES[0]);

// ---------- languages / i18n ----------
enum { S_TOGON,S_TOGOFF,S_ON1,S_ON2,S_OFF1,S_OFF2,S_REAL,S_AC,S_BAT,S_THEMES,S_LANG,S_UPD,S_SUP,
       S_CREDIT,S_TTOG,S_TAUTO,S_TSHOW,S_TQUIT,S_UNONE,S_UNONET,S_UBAD,S_ULATEST,S_UAVAIL,
       S_UDLFAIL,S_UBADHASH,S_ESTATE,S_EHOOK,S_WA, NSTR };
static const wchar_t *LANGNAME[] = {
  L"English", L"\u0639\u0631\u0628\u064A \u0645\u0635\u0631\u064A", L"\u0639\u0631\u0628\u064A \u0641\u0635\u062D\u0649",
  L"Espa\u00F1ol", L"Fran\u00E7ais", L"Deutsch", L"Portugu\u00EAs", L"\u0420\u0443\u0441\u0441\u043A\u0438\u0439",
  L"T\u00FCrk\u00E7e", L"\u4E2D\u6587", L"\u65E5\u672C\u8A9E", L"\u0939\u093F\u0928\u094D\u0926\u0940",
  L"Italiano", L"Bahasa Indonesia", L"\uD55C\uAD6D\uC5B4" };
static const bool LANG_RTL[] = { false,true,true,false,false,false,false,false,false,false,false,false,false,false,false };
static const wchar_t *LANG_FONT[] = { 0,L"Segoe UI",L"Segoe UI",0,0,0,0,0,0,L"Microsoft YaHei",L"Yu Gothic UI",L"Nirmala UI",0,0,L"Malgun Gothic" };
#define NLANG ((int)(sizeof(LANGNAME)/sizeof(LANGNAME[0])))

static const wchar_t *STR[NLANG][NSTR] = {
// English
{ L"Charger faked: ON",L"Charger faked: OFF",L"Every app now sees the charger connected.",L"Power reads handled: %ld",
  L"Apps see the real power state.",L"Tap the button above to turn it on.",L"Real power: %s, %d%%",L"charger connected",L"on battery",
  L"Themes",L"Language",L"Check for updates",L"Request feature or assistance",L"Developed by Dr Ahmad Adel",
  L"Fake charger (ON/OFF)",L"Start with Windows",L"Show window",L"Quit (disable)",
  L"Automatic updates are not set up yet.\nAsk the developer to enable them.",L"Could not reach the update server.",
  L"The update information was unreadable.",L"You already have the latest version.",
  L"A newer version (%s) is available.\nDownload and install it now?",L"Download failed.",
  L"The downloaded file failed its security check and was discarded.",L"Could not create shared state.",
  L"Could not install the hook. Try running as administrator.",L"Hello, I need assistance with Virtual Laptop Charger App" },
// Egyptian Arabic
{ L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0627\u062A\u0641\u0628\u0631\u0643: \u0634\u063A\u0651\u0627\u0644",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0627\u062A\u0641\u0628\u0631\u0643: \u0642\u0627\u0641\u0644",
  L"\u0643\u0644 \u0627\u0644\u0628\u0631\u0627\u0645\u062C \u0634\u0627\u064A\u0641\u0629 \u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u062A\u0648\u0635\u0651\u0644 \u062F\u0644\u0648\u0642\u062A\u064A.",
  L"\u0639\u062F\u062F \u0645\u0631\u0627\u062A \u0642\u0631\u0627\u0621\u0629 \u0627\u0644\u0634\u062D\u0646: %ld",
  L"\u0627\u0644\u0628\u0631\u0627\u0645\u062C \u0634\u0627\u064A\u0641\u0629 \u062D\u0627\u0644\u0629 \u0627\u0644\u0634\u062D\u0646 \u0627\u0644\u062D\u0642\u064A\u0642\u064A\u0629.",
  L"\u062F\u0648\u0633 \u0639\u0644\u0649 \u0627\u0644\u0632\u0631\u0627\u0631 \u0641\u0648\u0642 \u0639\u0634\u0627\u0646 \u062A\u0634\u063A\u0651\u0644\u0647.",
  L"\u0627\u0644\u0634\u062D\u0646 \u0627\u0644\u062D\u0642\u064A\u0642\u064A: %s\u060C %d%%",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u062A\u0648\u0635\u0651\u0644",L"\u0639\u0644\u0649 \u0627\u0644\u0628\u0637\u0627\u0631\u064A\u0629",
  L"\u0627\u0644\u062B\u064A\u0645\u0627\u062A",L"\u0627\u0644\u0644\u063A\u0629",L"\u062A\u0634\u064A\u0643 \u0639\u0644\u0649 \u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A",
  L"\u0627\u0637\u0644\u0628 \u0645\u064A\u0632\u0629 \u0623\u0648 \u0645\u0633\u0627\u0639\u062F\u0629",
  L"\u062A\u0637\u0648\u064A\u0631 \u062F. \u0623\u062D\u0645\u062F \u0639\u0627\u062F\u0644",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0627\u0644\u0645\u0641\u0628\u0631\u0643 (\u062A\u0634\u063A\u064A\u0644/\u0625\u064A\u0642\u0627\u0641)",
  L"\u064A\u0634\u062A\u063A\u0644 \u0645\u0639 \u0627\u0644\u0648\u064A\u0646\u062F\u0648\u0632",L"\u0627\u0638\u0647\u0631 \u0627\u0644\u0646\u0627\u0641\u0630\u0629",
  L"\u0627\u0642\u0641\u0644 (\u0648\u0639\u0637\u0651\u0644)",
  L"\u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A \u0627\u0644\u062A\u0644\u0642\u0627\u0626\u064A\u0629 \u0644\u0633\u0647 \u0645\u0634 \u0645\u062A\u0638\u0628\u0637\u0629.\n\u0643\u0644\u0651\u0645 \u0627\u0644\u0645\u0637\u0648\u0651\u0631 \u0639\u0634\u0627\u0646 \u064A\u0641\u0639\u0651\u0644\u0647\u0627.",
  L"\u0645\u0634 \u0642\u0627\u062F\u0631 \u0623\u0648\u0635\u0644 \u0644\u0633\u064A\u0631\u0641\u0631 \u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A.",
  L"\u0628\u064A\u0627\u0646\u0627\u062A \u0627\u0644\u062A\u062D\u062F\u064A\u062B \u0645\u0634 \u0645\u0642\u0631\u0648\u0621\u0629.",
  L"\u0625\u0646\u062A \u0639\u0644\u0649 \u0622\u062E\u0631 \u0625\u0635\u062F\u0627\u0631 \u062E\u0644\u0627\u0635.",
  L"\u0641\u064A\u0647 \u0625\u0635\u062F\u0627\u0631 \u0623\u062D\u062F\u062B (%s).\n\u062A\u0646\u0632\u0651\u0644\u0647 \u0648\u062A\u062B\u0628\u0651\u062A\u0647 \u062F\u0644\u0648\u0642\u062A\u064A\u061F",
  L"\u0627\u0644\u062A\u0646\u0632\u064A\u0644 \u0641\u0634\u0644.",
  L"\u0627\u0644\u0645\u0644\u0641 \u0627\u0644\u0644\u064A \u0627\u062A\u0646\u0632\u0651\u0644 \u0645\u0634 \u0633\u0644\u064A\u0645 \u0648\u0627\u062A\u0645\u0633\u062D.",
  L"\u0645\u0634 \u0642\u0627\u062F\u0631 \u0623\u0639\u0645\u0644 \u0627\u0644\u062D\u0627\u0644\u0629 \u0627\u0644\u0645\u0634\u062A\u0631\u0643\u0629.",
  L"\u0645\u0634 \u0642\u0627\u062F\u0631 \u0623\u0631\u0643\u0651\u0628 \u0627\u0644\u0647\u0648\u0643. \u062C\u0631\u0651\u0628 \u062A\u0634\u063A\u0651\u0644\u0647 \u0643\u0640 Administrator.",
  L"\u0627\u0644\u0633\u0644\u0627\u0645 \u0639\u0644\u064A\u0643\u0645\u060C \u0645\u062D\u062A\u0627\u062C \u0645\u0633\u0627\u0639\u062F\u0629 \u0641\u064A \u0628\u0631\u0646\u0627\u0645\u062C Virtual Laptop Charger" },
// Modern Standard Arabic
{ L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u064F\u0632\u064A\u0651\u0641: \u0645\u064F\u0641\u0639\u0651\u0644",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u064F\u0632\u064A\u0651\u0641: \u0645\u064F\u0639\u0637\u0651\u0644",
  L"\u062C\u0645\u064A\u0639 \u0627\u0644\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u062A\u0631\u0649 \u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u062A\u0635\u0644\u0627\u064B \u0627\u0644\u0622\u0646.",
  L"\u0639\u062F\u062F \u0642\u0631\u0627\u0621\u0627\u062A \u0627\u0644\u0637\u0627\u0642\u0629: %ld",
  L"\u0627\u0644\u062A\u0637\u0628\u064A\u0642\u0627\u062A \u062A\u0631\u0649 \u062D\u0627\u0644\u0629 \u0627\u0644\u0637\u0627\u0642\u0629 \u0627\u0644\u062D\u0642\u064A\u0642\u064A\u0629.",
  L"\u0627\u0636\u063A\u0637 \u0627\u0644\u0632\u0631 \u0628\u0627\u0644\u0623\u0639\u0644\u0649 \u0644\u062A\u0634\u063A\u064A\u0644\u0647.",
  L"\u0627\u0644\u0637\u0627\u0642\u0629 \u0627\u0644\u062D\u0642\u064A\u0642\u064A\u0629: %s\u060C %d%%",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0645\u062A\u0635\u0644",L"\u0639\u0644\u0649 \u0627\u0644\u0628\u0637\u0627\u0631\u064A\u0629",
  L"\u0627\u0644\u0633\u0645\u0627\u062A",L"\u0627\u0644\u0644\u063A\u0629",L"\u0627\u0644\u062A\u062D\u0642\u0642 \u0645\u0646 \u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A",
  L"\u0637\u0644\u0628 \u0645\u064A\u0632\u0629 \u0623\u0648 \u0645\u0633\u0627\u0639\u062F\u0629",
  L"\u062A\u0637\u0648\u064A\u0631 \u062F. \u0623\u062D\u0645\u062F \u0639\u0627\u062F\u0644",
  L"\u0627\u0644\u0634\u0627\u062D\u0646 \u0627\u0644\u0645\u064F\u0632\u064A\u0651\u0641 (\u062A\u0634\u063A\u064A\u0644/\u0625\u064A\u0642\u0627\u0641)",
  L"\u0627\u0644\u062A\u0634\u063A\u064A\u0644 \u0645\u0639 \u0648\u064A\u0646\u062F\u0648\u0632",L"\u0625\u0638\u0647\u0627\u0631 \u0627\u0644\u0646\u0627\u0641\u0630\u0629",
  L"\u0625\u0646\u0647\u0627\u0621 (\u0648\u062A\u0639\u0637\u064A\u0644)",
  L"\u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A \u0627\u0644\u062A\u0644\u0642\u0627\u0626\u064A\u0629 \u063A\u064A\u0631 \u0645\u064F\u0647\u064A\u0623\u0629 \u0628\u0639\u062F.\n\u0627\u0637\u0644\u0628 \u0645\u0646 \u0627\u0644\u0645\u0637\u0648\u0651\u0631 \u062A\u0641\u0639\u064A\u0644\u0647\u0627.",
  L"\u062A\u0639\u0630\u0651\u0631 \u0627\u0644\u0648\u0635\u0648\u0644 \u0625\u0644\u0649 \u062E\u0627\u062F\u0645 \u0627\u0644\u062A\u062D\u062F\u064A\u062B\u0627\u062A.",
  L"\u062A\u0639\u0630\u0651\u0631\u062A \u0642\u0631\u0627\u0621\u0629 \u0645\u0639\u0644\u0648\u0645\u0627\u062A \u0627\u0644\u062A\u062D\u062F\u064A\u062B.",
  L"\u0623\u0646\u062A \u062A\u0645\u0644\u0643 \u0623\u062D\u062F\u062B \u0625\u0635\u062F\u0627\u0631 \u0628\u0627\u0644\u0641\u0639\u0644.",
  L"\u064A\u062A\u0648\u0641\u0651\u0631 \u0625\u0635\u062F\u0627\u0631 \u0623\u062D\u062F\u062B (%s).\n\u0647\u0644 \u062A\u0631\u064A\u062F \u062A\u0646\u0632\u064A\u0644\u0647 \u0648\u062A\u062B\u0628\u064A\u062A\u0647 \u0627\u0644\u0622\u0646\u061F",
  L"\u0641\u0634\u0644 \u0627\u0644\u062A\u0646\u0632\u064A\u0644.",
  L"\u0641\u0634\u0644 \u0627\u0644\u0645\u0644\u0641 \u0627\u0644\u0630\u064A \u062A\u0645 \u062A\u0646\u0632\u064A\u0644\u0647 \u0641\u064A \u0641\u062D\u0635 \u0627\u0644\u0623\u0645\u0627\u0646 \u0648\u062A\u0645 \u062D\u0630\u0641\u0647.",
  L"\u062A\u0639\u0630\u0651\u0631 \u0625\u0646\u0634\u0627\u0621 \u0627\u0644\u062D\u0627\u0644\u0629 \u0627\u0644\u0645\u0634\u062A\u0631\u0643\u0629.",
  L"\u062A\u0639\u0630\u0651\u0631 \u062A\u062B\u0628\u064A\u062A \u0627\u0644\u062E\u0637\u0651\u0627\u0641. \u062C\u0631\u0651\u0628 \u0627\u0644\u062A\u0634\u063A\u064A\u0644 \u0643\u0645\u0633\u0624\u0648\u0644.",
  L"\u0645\u0631\u062D\u0628\u064B\u0627\u060C \u0623\u062D\u062A\u0627\u062C \u0625\u0644\u0649 \u0645\u0633\u0627\u0639\u062F\u0629 \u0641\u064A \u062A\u0637\u0628\u064A\u0642 Virtual Laptop Charger" },
// Spanish
{ L"Cargador simulado: ACTIVADO",L"Cargador simulado: DESACTIVADO",L"Ahora todas las apps ven el cargador conectado.",L"Lecturas de energ\u00EDa: %ld",
  L"Las apps ven el estado real de energ\u00EDa.",L"Pulsa el bot\u00F3n de arriba para activarlo.",L"Energ\u00EDa real: %s, %d%%",L"cargador conectado",L"con bater\u00EDa",
  L"Temas",L"Idioma",L"Buscar actualizaciones",L"Solicitar funci\u00F3n o ayuda",L"Desarrollado por Dr. Ahmad Adel",
  L"Cargador simulado (S\u00CD/NO)",L"Iniciar con Windows",L"Mostrar ventana",L"Salir (desactivar)",
  L"Las actualizaciones autom\u00E1ticas a\u00FAn no est\u00E1n configuradas.\nPide al desarrollador que las active.",L"No se pudo conectar al servidor de actualizaciones.",
  L"No se pudo leer la informaci\u00F3n de actualizaci\u00F3n.",L"Ya tienes la \u00FAltima versi\u00F3n.",
  L"Hay una versi\u00F3n m\u00E1s reciente (%s).\n\u00BFDescargarla e instalarla ahora?",L"Error al descargar.",
  L"El archivo descargado no pas\u00F3 la verificaci\u00F3n de seguridad y se elimin\u00F3.",L"No se pudo crear el estado compartido.",
  L"No se pudo instalar el hook. Ejec\u00FAtalo como administrador.",L"Hola, necesito ayuda con la app Virtual Laptop Charger" },
// French
{ L"Chargeur simul\u00E9 : ACTIV\u00C9",L"Chargeur simul\u00E9 : D\u00C9SACTIV\u00C9",L"Toutes les applis voient le chargeur branch\u00E9.",L"Lectures d'alimentation : %ld",
  L"Les applis voient l'\u00E9tat r\u00E9el de l'alimentation.",L"Appuyez sur le bouton ci-dessus pour l'activer.",L"Alimentation r\u00E9elle : %s, %d%%",L"chargeur branch\u00E9",L"sur batterie",
  L"Th\u00E8mes",L"Langue",L"Rechercher des mises \u00E0 jour",L"Demander une fonction ou de l'aide",L"D\u00E9velopp\u00E9 par Dr Ahmad Adel",
  L"Chargeur simul\u00E9 (ON/OFF)",L"D\u00E9marrer avec Windows",L"Afficher la fen\u00EAtre",L"Quitter (d\u00E9sactiver)",
  L"Les mises \u00E0 jour automatiques ne sont pas encore configur\u00E9es.\nDemandez au d\u00E9veloppeur de les activer.",L"Impossible de joindre le serveur de mise \u00E0 jour.",
  L"Informations de mise \u00E0 jour illisibles.",L"Vous avez d\u00E9j\u00E0 la derni\u00E8re version.",
  L"Une version plus r\u00E9cente (%s) est disponible.\nLa t\u00E9l\u00E9charger et l'installer maintenant ?",L"\u00C9chec du t\u00E9l\u00E9chargement.",
  L"Le fichier t\u00E9l\u00E9charg\u00E9 a \u00E9chou\u00E9 au contr\u00F4le de s\u00E9curit\u00E9 et a \u00E9t\u00E9 supprim\u00E9.",L"Impossible de cr\u00E9er l'\u00E9tat partag\u00E9.",
  L"Impossible d'installer le hook. Lancez en tant qu'administrateur.",L"Bonjour, j'ai besoin d'aide avec l'application Virtual Laptop Charger" },
// German
{ L"Ladeger\u00E4t vorget\u00E4uscht: EIN",L"Ladeger\u00E4t vorget\u00E4uscht: AUS",L"Alle Apps sehen das Ladeger\u00E4t jetzt als angeschlossen.",L"Energieabfragen: %ld",
  L"Apps sehen den echten Energiestatus.",L"Tippe oben auf die Schaltfl\u00E4che, um es einzuschalten.",L"Echte Energie: %s, %d%%",L"Ladeger\u00E4t angeschlossen",L"im Akkubetrieb",
  L"Designs",L"Sprache",L"Nach Updates suchen",L"Funktion oder Hilfe anfragen",L"Entwickelt von Dr. Ahmad Adel",
  L"Ladeger\u00E4t vort\u00E4uschen (EIN/AUS)",L"Mit Windows starten",L"Fenster anzeigen",L"Beenden (deaktivieren)",
  L"Automatische Updates sind noch nicht eingerichtet.\nBitte den Entwickler, sie zu aktivieren.",L"Update-Server nicht erreichbar.",
  L"Update-Informationen nicht lesbar.",L"Du hast bereits die neueste Version.",
  L"Eine neuere Version (%s) ist verf\u00FCgbar.\nJetzt herunterladen und installieren?",L"Download fehlgeschlagen.",
  L"Die heruntergeladene Datei hat die Sicherheitspr\u00FCfung nicht bestanden und wurde gel\u00F6scht.",L"Gemeinsamer Status konnte nicht erstellt werden.",
  L"Hook konnte nicht installiert werden. Als Administrator ausf\u00FChren.",L"Hallo, ich brauche Hilfe mit der App Virtual Laptop Charger" },
// Portuguese
{ L"Carregador simulado: LIGADO",L"Carregador simulado: DESLIGADO",L"Agora todos os apps veem o carregador conectado.",L"Leituras de energia: %ld",
  L"Os apps veem o estado real de energia.",L"Toque no bot\u00E3o acima para ativar.",L"Energia real: %s, %d%%",L"carregador conectado",L"na bateria",
  L"Temas",L"Idioma",L"Verificar atualiza\u00E7\u00F5es",L"Solicitar recurso ou ajuda",L"Desenvolvido por Dr. Ahmad Adel",
  L"Carregador simulado (LIG/DESL)",L"Iniciar com o Windows",L"Mostrar janela",L"Sair (desativar)",
  L"As atualiza\u00E7\u00F5es autom\u00E1ticas ainda n\u00E3o est\u00E3o configuradas.\nPe\u00E7a ao desenvolvedor para ativ\u00E1-las.",L"N\u00E3o foi poss\u00EDvel acessar o servidor de atualiza\u00E7\u00F5es.",
  L"N\u00E3o foi poss\u00EDvel ler as informa\u00E7\u00F5es de atualiza\u00E7\u00E3o.",L"Voc\u00EA j\u00E1 tem a vers\u00E3o mais recente.",
  L"H\u00E1 uma vers\u00E3o mais recente (%s).\nBaixar e instalar agora?",L"Falha no download.",
  L"O arquivo baixado falhou na verifica\u00E7\u00E3o de seguran\u00E7a e foi exclu\u00EDdo.",L"N\u00E3o foi poss\u00EDvel criar o estado compartilhado.",
  L"N\u00E3o foi poss\u00EDvel instalar o hook. Execute como administrador.",L"Ol\u00E1, preciso de ajuda com o app Virtual Laptop Charger" },
// Russian
{ L"\u0417\u0430\u0440\u044F\u0434\u043A\u0430 \u043F\u043E\u0434\u0434\u0435\u043B\u0430\u043D\u0430: \u0412\u041A\u041B",L"\u0417\u0430\u0440\u044F\u0434\u043A\u0430 \u043F\u043E\u0434\u0434\u0435\u043B\u0430\u043D\u0430: \u0412\u042B\u041A\u041B",
  L"\u0422\u0435\u043F\u0435\u0440\u044C \u0432\u0441\u0435 \u043F\u0440\u0438\u043B\u043E\u0436\u0435\u043D\u0438\u044F \u0432\u0438\u0434\u044F\u0442 \u0437\u0430\u0440\u044F\u0434\u043D\u043E\u0435 \u043F\u043E\u0434\u043A\u043B\u044E\u0447\u0451\u043D\u043D\u044B\u043C.",
  L"\u0417\u0430\u043F\u0440\u043E\u0441\u043E\u0432 \u043F\u0438\u0442\u0430\u043D\u0438\u044F: %ld",
  L"\u041F\u0440\u0438\u043B\u043E\u0436\u0435\u043D\u0438\u044F \u0432\u0438\u0434\u044F\u0442 \u0440\u0435\u0430\u043B\u044C\u043D\u043E\u0435 \u0441\u043E\u0441\u0442\u043E\u044F\u043D\u0438\u0435 \u043F\u0438\u0442\u0430\u043D\u0438\u044F.",
  L"\u041D\u0430\u0436\u043C\u0438\u0442\u0435 \u043A\u043D\u043E\u043F\u043A\u0443 \u0432\u044B\u0448\u0435, \u0447\u0442\u043E\u0431\u044B \u0432\u043A\u043B\u044E\u0447\u0438\u0442\u044C.",
  L"\u0420\u0435\u0430\u043B\u044C\u043D\u043E\u0435 \u043F\u0438\u0442\u0430\u043D\u0438\u0435: %s, %d%%",
  L"\u0437\u0430\u0440\u044F\u0434\u043D\u043E\u0435 \u043F\u043E\u0434\u043A\u043B\u044E\u0447\u0435\u043D\u043E",L"\u043E\u0442 \u0431\u0430\u0442\u0430\u0440\u0435\u0438",
  L"\u0422\u0435\u043C\u044B",L"\u042F\u0437\u044B\u043A",L"\u041F\u0440\u043E\u0432\u0435\u0440\u0438\u0442\u044C \u043E\u0431\u043D\u043E\u0432\u043B\u0435\u043D\u0438\u044F",
  L"\u0417\u0430\u043F\u0440\u043E\u0441\u0438\u0442\u044C \u0444\u0443\u043D\u043A\u0446\u0438\u044E \u0438\u043B\u0438 \u043F\u043E\u043C\u043E\u0449\u044C",L"\u0420\u0430\u0437\u0440\u0430\u0431\u043E\u0442\u0430\u043D\u043E Dr Ahmad Adel",
  L"\u041F\u043E\u0434\u0434\u0435\u043B\u044C\u043D\u0430\u044F \u0437\u0430\u0440\u044F\u0434\u043A\u0430 (\u0412\u041A\u041B/\u0412\u042B\u041A\u041B)",
  L"\u0417\u0430\u043F\u0443\u0441\u043A\u0430\u0442\u044C \u0441 Windows",L"\u041F\u043E\u043A\u0430\u0437\u0430\u0442\u044C \u043E\u043A\u043D\u043E",L"\u0412\u044B\u0445\u043E\u0434 (\u043E\u0442\u043A\u043B\u044E\u0447\u0438\u0442\u044C)",
  L"\u0410\u0432\u0442\u043E\u043E\u0431\u043D\u043E\u0432\u043B\u0435\u043D\u0438\u044F \u0435\u0449\u0451 \u043D\u0435 \u043D\u0430\u0441\u0442\u0440\u043E\u0435\u043D\u044B.\n\u041F\u043E\u043F\u0440\u043E\u0441\u0438\u0442\u0435 \u0440\u0430\u0437\u0440\u0430\u0431\u043E\u0442\u0447\u0438\u043A\u0430 \u0432\u043A\u043B\u044E\u0447\u0438\u0442\u044C \u0438\u0445.",
  L"\u041D\u0435 \u0443\u0434\u0430\u043B\u043E\u0441\u044C \u0441\u0432\u044F\u0437\u0430\u0442\u044C\u0441\u044F \u0441 \u0441\u0435\u0440\u0432\u0435\u0440\u043E\u043C \u043E\u0431\u043D\u043E\u0432\u043B\u0435\u043D\u0438\u0439.",
  L"\u041D\u0435 \u0443\u0434\u0430\u043B\u043E\u0441\u044C \u043F\u0440\u043E\u0447\u0438\u0442\u0430\u0442\u044C \u0438\u043D\u0444\u043E\u0440\u043C\u0430\u0446\u0438\u044E \u043E\u0431 \u043E\u0431\u043D\u043E\u0432\u043B\u0435\u043D\u0438\u0438.",
  L"\u0423 \u0432\u0430\u0441 \u0443\u0436\u0435 \u043F\u043E\u0441\u043B\u0435\u0434\u043D\u044F\u044F \u0432\u0435\u0440\u0441\u0438\u044F.",
  L"\u0414\u043E\u0441\u0442\u0443\u043F\u043D\u0430 \u043D\u043E\u0432\u0430\u044F \u0432\u0435\u0440\u0441\u0438\u044F (%s).\n\u0421\u043A\u0430\u0447\u0430\u0442\u044C \u0438 \u0443\u0441\u0442\u0430\u043D\u043E\u0432\u0438\u0442\u044C \u0441\u0435\u0439\u0447\u0430\u0441?",
  L"\u041E\u0448\u0438\u0431\u043A\u0430 \u0437\u0430\u0433\u0440\u0443\u0437\u043A\u0438.",
  L"\u0417\u0430\u0433\u0440\u0443\u0436\u0435\u043D\u043D\u044B\u0439 \u0444\u0430\u0439\u043B \u043D\u0435 \u043F\u0440\u043E\u0448\u0451\u043B \u043F\u0440\u043E\u0432\u0435\u0440\u043A\u0443 \u0431\u0435\u0437\u043E\u043F\u0430\u0441\u043D\u043E\u0441\u0442\u0438 \u0438 \u0431\u044B\u043B \u0443\u0434\u0430\u043B\u0451\u043D.",
  L"\u041D\u0435 \u0443\u0434\u0430\u043B\u043E\u0441\u044C \u0441\u043E\u0437\u0434\u0430\u0442\u044C \u043E\u0431\u0449\u0435\u0435 \u0441\u043E\u0441\u0442\u043E\u044F\u043D\u0438\u0435.",
  L"\u041D\u0435 \u0443\u0434\u0430\u043B\u043E\u0441\u044C \u0443\u0441\u0442\u0430\u043D\u043E\u0432\u0438\u0442\u044C \u043F\u0435\u0440\u0435\u0445\u0432\u0430\u0442\u0447\u0438\u043A. \u0417\u0430\u043F\u0443\u0441\u0442\u0438\u0442\u0435 \u043E\u0442 \u0438\u043C\u0435\u043D\u0438 \u0430\u0434\u043C\u0438\u043D\u0438\u0441\u0442\u0440\u0430\u0442\u043E\u0440\u0430.",
  L"\u0417\u0434\u0440\u0430\u0432\u0441\u0442\u0432\u0443\u0439\u0442\u0435, \u043C\u043D\u0435 \u043D\u0443\u0436\u043D\u0430 \u043F\u043E\u043C\u043E\u0449\u044C \u0441 \u043F\u0440\u0438\u043B\u043E\u0436\u0435\u043D\u0438\u0435\u043C Virtual Laptop Charger" },
// Turkish
{ L"Sahte \u015Farj: A\u00C7IK",L"Sahte \u015Farj: KAPALI",L"Art\u0131k t\u00FCm uygulamalar \u015Farj\u0131 ba\u011Fl\u0131 g\u00F6r\u00FCyor.",L"G\u00FC\u00E7 okumalar\u0131: %ld",
  L"Uygulamalar ger\u00E7ek g\u00FC\u00E7 durumunu g\u00F6r\u00FCyor.",L"A\u00E7mak i\u00E7in yukar\u0131daki d\u00FC\u011Fmeye dokunun.",L"Ger\u00E7ek g\u00FC\u00E7: %s, %d%%",L"\u015Farj ba\u011Fl\u0131",L"pilde",
  L"Temalar",L"Dil",L"G\u00FCncellemeleri denetle",L"\u00D6zellik veya yard\u0131m iste",L"Geli\u015Ftiren Dr Ahmad Adel",
  L"Sahte \u015Farj (A\u00C7IK/KAPALI)",L"Windows ile ba\u015Flat",L"Pencereyi g\u00F6ster",L"\u00C7\u0131k (devre d\u0131\u015F\u0131 b\u0131rak)",
  L"Otomatik g\u00FCncellemeler hen\u00FCz ayarlanmad\u0131.\nGeli\u015Ftiriciden etkinle\u015Ftirmesini isteyin.",L"G\u00FCncelleme sunucusuna ula\u015F\u0131lamad\u0131.",
  L"G\u00FCncelleme bilgileri okunamad\u0131.",L"Zaten en son s\u00FCr\u00FCme sahipsiniz.",
  L"Daha yeni bir s\u00FCr\u00FCm (%s) mevcut.\n\u015Eimdi indirilip kurulsun mu?",L"\u0130ndirme ba\u015Far\u0131s\u0131z.",
  L"\u0130ndirilen dosya g\u00FCvenlik kontrol\u00FCn\u00FC ge\u00E7emedi ve silindi.",L"Payla\u015F\u0131lan durum olu\u015Fturulamad\u0131.",
  L"Kanca kurulamad\u0131. Y\u00F6netici olarak \u00E7al\u0131\u015Ft\u0131r\u0131n.",L"Merhaba, Virtual Laptop Charger uygulamas\u0131nda yard\u0131ma ihtiyac\u0131m var" },
// Chinese (Simplified)
{ L"\u5145\u7535\u5668\u4F2A\u88C5\uFF1A\u5F00",L"\u5145\u7535\u5668\u4F2A\u88C5\uFF1A\u5173",L"\u73B0\u5728\u6240\u6709\u5E94\u7528\u90FD\u8BA4\u4E3A\u5145\u7535\u5668\u5DF2\u8FDE\u63A5\u3002",L"\u7535\u6E90\u8BFB\u53D6\u6B21\u6570\uFF1A%ld",
  L"\u5E94\u7528\u770B\u5230\u771F\u5B9E\u7684\u7535\u6E90\u72B6\u6001\u3002",L"\u70B9\u51FB\u4E0A\u65B9\u6309\u94AE\u5F00\u542F\u3002",L"\u771F\u5B9E\u7535\u6E90\uFF1A%s\uFF0C%d%%",L"\u5145\u7535\u5668\u5DF2\u8FDE\u63A5",L"\u4F7F\u7528\u7535\u6C60",
  L"\u4E3B\u9898",L"\u8BED\u8A00",L"\u68C0\u67E5\u66F4\u65B0",L"\u8BF7\u6C42\u529F\u80FD\u6216\u5E2E\u52A9",L"\u7531 Dr Ahmad Adel \u5F00\u53D1",
  L"\u4F2A\u88C5\u5145\u7535\u5668\uFF08\u5F00/\u5173\uFF09",L"\u968F Windows \u542F\u52A8",L"\u663E\u793A\u7A97\u53E3",L"\u9000\u51FA\uFF08\u7981\u7528\uFF09",
  L"\u81EA\u52A8\u66F4\u65B0\u5C1A\u672A\u8BBE\u7F6E\u3002\n\u8BF7\u8BA9\u5F00\u53D1\u8005\u542F\u7528\u3002",L"\u65E0\u6CD5\u8FDE\u63A5\u66F4\u65B0\u670D\u52A1\u5668\u3002",
  L"\u65E0\u6CD5\u8BFB\u53D6\u66F4\u65B0\u4FE1\u606F\u3002",L"\u4F60\u5DF2\u662F\u6700\u65B0\u7248\u672C\u3002",
  L"\u6709\u65B0\u7248\u672C (%s)\u3002\n\u73B0\u5728\u4E0B\u8F7D\u5E76\u5B89\u88C5\u5417\uFF1F",L"\u4E0B\u8F7D\u5931\u8D25\u3002",
  L"\u4E0B\u8F7D\u7684\u6587\u4EF6\u672A\u901A\u8FC7\u5B89\u5168\u6821\u9A8C\uFF0C\u5DF2\u5220\u9664\u3002",L"\u65E0\u6CD5\u521B\u5EFA\u5171\u4EAB\u72B6\u6001\u3002",
  L"\u65E0\u6CD5\u5B89\u88C5\u94A9\u5B50\u3002\u8BF7\u4EE5\u7BA1\u7406\u5458\u8EAB\u4EFD\u8FD0\u884C\u3002",L"\u4F60\u597D\uFF0C\u6211\u9700\u8981 Virtual Laptop Charger \u5E94\u7528\u7684\u5E2E\u52A9" },
// Japanese
{ L"\u5145\u96FB\u5668\u3092\u507D\u88C5\uFF1A\u30AA\u30F3",L"\u5145\u96FB\u5668\u3092\u507D\u88C5\uFF1A\u30AA\u30D5",L"\u3059\u3079\u3066\u306E\u30A2\u30D7\u30EA\u304C\u5145\u96FB\u5668\u63A5\u7D9A\u4E2D\u3068\u8A8D\u8B58\u3057\u307E\u3059\u3002",L"\u96FB\u6E90\u8AAD\u307F\u53D6\u308A\u56DE\u6570\uFF1A%ld",
  L"\u30A2\u30D7\u30EA\u306F\u5B9F\u969B\u306E\u96FB\u6E90\u72B6\u614B\u3092\u898B\u307E\u3059\u3002",L"\u4E0A\u306E\u30DC\u30BF\u30F3\u3092\u62BC\u3057\u3066\u30AA\u30F3\u306B\u3057\u307E\u3059\u3002",L"\u5B9F\u969B\u306E\u96FB\u6E90\uFF1A%s\u3001%d%%",L"\u5145\u96FB\u5668\u63A5\u7D9A\u4E2D",L"\u30D0\u30C3\u30C6\u30EA\u30FC\u99C6\u52D5",
  L"\u30C6\u30FC\u30DE",L"\u8A00\u8A9E",L"\u66F4\u65B0\u3092\u78BA\u8A8D",L"\u6A5F\u80FD\u3084\u30B5\u30DD\u30FC\u30C8\u3092\u4F9D\u983C",L"\u958B\u767A\u8005 Dr Ahmad Adel",
  L"\u507D\u88C5\u5145\u96FB\u5668\uFF08\u30AA\u30F3/\u30AA\u30D5\uFF09",L"Windows \u3068\u5171\u306B\u8D77\u52D5",L"\u30A6\u30A3\u30F3\u30C9\u30A6\u3092\u8868\u793A",L"\u7D42\u4E86\uFF08\u7121\u52B9\u5316\uFF09",
  L"\u81EA\u52D5\u66F4\u65B0\u306F\u307E\u3060\u8A2D\u5B9A\u3055\u308C\u3066\u3044\u307E\u305B\u3093\u3002\n\u958B\u767A\u8005\u306B\u6709\u52B9\u5316\u3092\u4F9D\u983C\u3057\u3066\u304F\u3060\u3055\u3044\u3002",L"\u66F4\u65B0\u30B5\u30FC\u30D0\u30FC\u306B\u63A5\u7D9A\u3067\u304D\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
  L"\u66F4\u65B0\u60C5\u5831\u3092\u8AAD\u307F\u53D6\u308C\u307E\u305B\u3093\u3067\u3057\u305F\u3002",L"\u3059\u3067\u306B\u6700\u65B0\u30D0\u30FC\u30B8\u30E7\u30F3\u3067\u3059\u3002",
  L"\u65B0\u3057\u3044\u30D0\u30FC\u30B8\u30E7\u30F3 (%s) \u304C\u3042\u308A\u307E\u3059\u3002\n\u4ECA\u3059\u3050\u30C0\u30A6\u30F3\u30ED\u30FC\u30C9\u3057\u3066\u30A4\u30F3\u30B9\u30C8\u30FC\u30EB\u3057\u307E\u3059\u304B\uFF1F",L"\u30C0\u30A6\u30F3\u30ED\u30FC\u30C9\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002",
  L"\u30C0\u30A6\u30F3\u30ED\u30FC\u30C9\u3057\u305F\u30D5\u30A1\u30A4\u30EB\u306F\u30BB\u30AD\u30E5\u30EA\u30C6\u30A3\u691C\u67FB\u306B\u5931\u6557\u3057\u3001\u524A\u9664\u3055\u308C\u307E\u3057\u305F\u3002",L"\u5171\u6709\u72B6\u614B\u3092\u4F5C\u6210\u3067\u304D\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
  L"\u30D5\u30C3\u30AF\u3092\u30A4\u30F3\u30B9\u30C8\u30FC\u30EB\u3067\u304D\u307E\u305B\u3093\u3067\u3057\u305F\u3002\u7BA1\u7406\u8005\u3068\u3057\u3066\u5B9F\u884C\u3057\u3066\u304F\u3060\u3055\u3044\u3002",L"\u3053\u3093\u306B\u3061\u306F\u3001Virtual Laptop Charger \u30A2\u30D7\u30EA\u306E\u30B5\u30DD\u30FC\u30C8\u304C\u5FC5\u8981\u3067\u3059" },
// Hindi
{ L"\u0928\u0915\u0932\u0940 \u091A\u093E\u0930\u094D\u091C\u0930: \u091A\u093E\u0932\u0942",L"\u0928\u0915\u0932\u0940 \u091A\u093E\u0930\u094D\u091C\u0930: \u092C\u0902\u0926",L"\u0905\u092C \u0938\u092D\u0940 \u0910\u092A\u094D\u0938 \u091A\u093E\u0930\u094D\u091C\u0930 \u0915\u094B \u091C\u0941\u0921\u093C\u093E \u0939\u0941\u0906 \u0926\u0947\u0916\u0924\u0947 \u0939\u0948\u0902\u0964",L"\u092A\u093E\u0935\u0930 \u0930\u0940\u0921: %ld",
  L"\u0910\u092A\u094D\u0938 \u0905\u0938\u0932\u0940 \u092A\u093E\u0935\u0930 \u0938\u094D\u0925\u093F\u0924\u093F \u0926\u0947\u0916\u0924\u0947 \u0939\u0948\u0902\u0964",L"\u0907\u0938\u0947 \u091A\u093E\u0932\u0942 \u0915\u0930\u0928\u0947 \u0915\u0947 \u0932\u093F\u090F \u090A\u092A\u0930 \u0915\u093E \u092C\u091F\u0928 \u0926\u092C\u093E\u090F\u0901\u0964",L"\u0905\u0938\u0932\u0940 \u092A\u093E\u0935\u0930: %s, %d%%",L"\u091A\u093E\u0930\u094D\u091C\u0930 \u091C\u0941\u0921\u093C\u093E \u0939\u0948",L"\u092C\u0948\u091F\u0930\u0940 \u092A\u0930",
  L"\u0925\u0940\u092E",L"\u092D\u093E\u0937\u093E",L"\u0905\u092A\u0921\u0947\u091F \u091C\u093E\u0901\u091A\u0947\u0902",L"\u0938\u0941\u0935\u093F\u0927\u093E \u092F\u093E \u0938\u0939\u093E\u092F\u0924\u093E \u0915\u093E \u0905\u0928\u0941\u0930\u094B\u0927 \u0915\u0930\u0947\u0902",L"\u0928\u093F\u0930\u094D\u092E\u093E\u0924\u093E Dr Ahmad Adel",
  L"\u0928\u0915\u0932\u0940 \u091A\u093E\u0930\u094D\u091C\u0930 (\u091A\u093E\u0932\u0942/\u092C\u0902\u0926)",L"\u0935\u093F\u0902\u0921\u094B\u091C\u093C \u0915\u0947 \u0938\u093E\u0925 \u0936\u0941\u0930\u0942 \u0915\u0930\u0947\u0902",L"\u0935\u093F\u0902\u0921\u094B \u0926\u093F\u0916\u093E\u090F\u0901",L"\u092C\u0902\u0926 \u0915\u0930\u0947\u0902 (\u0928\u093F\u0937\u094D\u0915\u094D\u0930\u093F\u092F)",
  L"\u0938\u094D\u0935\u091A\u093E\u0932\u093F\u0924 \u0905\u092A\u0921\u0947\u091F \u0905\u092D\u0940 \u0938\u0947\u091F \u0928\u0939\u0940\u0902 \u0939\u0948\u0902\u0964\n\u0921\u0947\u0935\u0932\u092A\u0930 \u0938\u0947 \u0907\u0928\u094D\u0939\u0947\u0902 \u0938\u0915\u094D\u0937\u092E \u0915\u0930\u0928\u0947 \u0915\u094B \u0915\u0939\u0947\u0902\u0964",L"\u0905\u092A\u0921\u0947\u091F \u0938\u0930\u094D\u0935\u0930 \u0924\u0915 \u0928\u0939\u0940\u0902 \u092A\u0939\u0941\u0901\u091A \u0938\u0915\u0947\u0964",
  L"\u0905\u092A\u0921\u0947\u091F \u091C\u093E\u0928\u0915\u093E\u0930\u0940 \u092A\u0922\u093C\u0940 \u0928\u0939\u0940\u0902 \u091C\u093E \u0938\u0915\u0940\u0964",L"\u0906\u092A\u0915\u0947 \u092A\u093E\u0938 \u092A\u0939\u0932\u0947 \u0938\u0947 \u0939\u0940 \u0928\u0935\u0940\u0928\u0924\u092E \u0938\u0902\u0938\u094D\u0915\u0930\u0923 \u0939\u0948\u0964",
  L"\u0928\u092F\u093E \u0938\u0902\u0938\u094D\u0915\u0930\u0923 (%s) \u0909\u092A\u0932\u092C\u094D\u0927 \u0939\u0948\u0964\n\u0905\u092D\u0940 \u0921\u093E\u0909\u0928\u0932\u094B\u0921 \u0914\u0930 \u0907\u0902\u0938\u094D\u091F\u0949\u0932 \u0915\u0930\u0947\u0902?",L"\u0921\u093E\u0909\u0928\u0932\u094B\u0921 \u0935\u093F\u092B\u0932\u0964",
  L"\u0921\u093E\u0909\u0928\u0932\u094B\u0921 \u0915\u0940 \u0917\u0908 \u092B\u093C\u093E\u0907\u0932 \u0938\u0941\u0930\u0915\u094D\u0937\u093E \u091C\u093E\u0901\u091A \u092E\u0947\u0902 \u0935\u093F\u092B\u0932 \u0930\u0939\u0940 \u0914\u0930 \u0939\u091F\u093E \u0926\u0940 \u0917\u0908\u0964",L"\u0938\u093E\u091D\u093E \u0938\u094D\u0925\u093F\u0924\u093F \u0928\u0939\u0940\u0902 \u092C\u0928\u093E \u0938\u0915\u0947\u0964",
  L"\u0939\u0941\u0915 \u0907\u0902\u0938\u094D\u091F\u0949\u0932 \u0928\u0939\u0940\u0902 \u0939\u094B \u0938\u0915\u093E\u0964 \u0935\u094D\u092F\u0935\u0938\u094D\u0925\u093E\u092A\u0915 \u0915\u0947 \u0930\u0942\u092A \u092E\u0947\u0902 \u091A\u0932\u093E\u090F\u0901\u0964",L"\u0928\u092E\u0938\u094D\u0924\u0947, \u092E\u0941\u091D\u0947 Virtual Laptop Charger \u0910\u092A \u092E\u0947\u0902 \u0938\u0939\u093E\u092F\u0924\u093E \u091A\u093E\u0939\u093F\u090F" },
// Italian
{ L"Caricatore simulato: ON",L"Caricatore simulato: OFF",L"Ora tutte le app vedono il caricatore collegato.",L"Letture di alimentazione: %ld",
  L"Le app vedono lo stato reale dell'alimentazione.",L"Tocca il pulsante sopra per attivarlo.",L"Alimentazione reale: %s, %d%%",L"caricatore collegato",L"a batteria",
  L"Temi",L"Lingua",L"Controlla aggiornamenti",L"Richiedi funzione o assistenza",L"Sviluppato da Dr Ahmad Adel",
  L"Caricatore simulato (ON/OFF)",L"Avvia con Windows",L"Mostra finestra",L"Esci (disattiva)",
  L"Gli aggiornamenti automatici non sono ancora configurati.\nChiedi allo sviluppatore di attivarli.",L"Impossibile raggiungere il server degli aggiornamenti.",
  L"Impossibile leggere le informazioni di aggiornamento.",L"Hai gi\u00E0 l'ultima versione.",
  L"\u00C8 disponibile una versione pi\u00F9 recente (%s).\nScaricarla e installarla ora?",L"Download non riuscito.",
  L"Il file scaricato non ha superato il controllo di sicurezza ed \u00E8 stato eliminato.",L"Impossibile creare lo stato condiviso.",
  L"Impossibile installare l'hook. Esegui come amministratore.",L"Ciao, ho bisogno di aiuto con l'app Virtual Laptop Charger" },
// Indonesian
{ L"Pengecas dipalsukan: AKTIF",L"Pengecas dipalsukan: NONAKTIF",L"Kini semua aplikasi melihat pengecas tersambung.",L"Pembacaan daya: %ld",
  L"Aplikasi melihat status daya sebenarnya.",L"Ketuk tombol di atas untuk mengaktifkan.",L"Daya sebenarnya: %s, %d%%",L"pengecas tersambung",L"memakai baterai",
  L"Tema",L"Bahasa",L"Periksa pembaruan",L"Minta fitur atau bantuan",L"Dikembangkan oleh Dr Ahmad Adel",
  L"Pengecas palsu (AKTIF/NONAKTIF)",L"Jalankan saat Windows mulai",L"Tampilkan jendela",L"Keluar (nonaktifkan)",
  L"Pembaruan otomatis belum disiapkan.\nMinta pengembang mengaktifkannya.",L"Tidak dapat menjangkau server pembaruan.",
  L"Informasi pembaruan tidak terbaca.",L"Anda sudah memiliki versi terbaru.",
  L"Versi lebih baru (%s) tersedia.\nUnduh dan pasang sekarang?",L"Unduhan gagal.",
  L"Berkas yang diunduh gagal pemeriksaan keamanan dan telah dihapus.",L"Tidak dapat membuat status bersama.",
  L"Tidak dapat memasang hook. Jalankan sebagai administrator.",L"Halo, saya butuh bantuan dengan aplikasi Virtual Laptop Charger" },
// Korean
{ L"\uCDA9\uC804\uAE30 \uC704\uC7A5: \uCF1C\uC9D0",L"\uCDA9\uC804\uAE30 \uC704\uC7A5: \uAEBC\uC9D0",L"\uC774\uC81C \uBAA8\uB4E0 \uC571\uC774 \uCDA9\uC804\uAE30\uAC00 \uC5F0\uACB0\uB41C \uAC83\uC73C\uB85C \uC778\uC2DD\uD569\uB2C8\uB2E4.",L"\uC804\uC6D0 \uC870\uD68C \uD69F\uC218: %ld",
  L"\uC571\uC774 \uC2E4\uC81C \uC804\uC6D0 \uC0C1\uD0DC\uB97C \uBD05\uB2C8\uB2E4.",L"\uC704 \uBC84\uD2BC\uC744 \uB20C\uB7EC \uCF1C\uC138\uC694.",L"\uC2E4\uC81C \uC804\uC6D0: %s, %d%%",L"\uCDA9\uC804\uAE30 \uC5F0\uACB0\uB428",L"\uBC30\uD130\uB9AC \uC0AC\uC6A9",
  L"\uD14C\uB9C8",L"\uC5B8\uC5B4",L"\uC5C5\uB370\uC774\uD2B8 \uD655\uC778",L"\uAE30\uB2A5 \uB610\uB294 \uC9C0\uC6D0 \uC694\uCCAD",L"\uAC1C\uBC1C: Dr Ahmad Adel",
  L"\uAC00\uC9DC \uCDA9\uC804\uAE30 (\uCF1C\uAE30/\uB044\uAE30)",L"Windows\uC640 \uD568\uAED8 \uC2DC\uC791",L"\uCC3D \uD45C\uC2DC",L"\uC885\uB8CC(\uBE44\uD65C\uC131\uD654)",
  L"\uC790\uB3D9 \uC5C5\uB370\uC774\uD2B8\uAC00 \uC544\uC9C1 \uC124\uC815\uB418\uC9C0 \uC54A\uC558\uC2B5\uB2C8\uB2E4.\n\uAC1C\uBC1C\uC790\uC5D0\uAC8C \uD65C\uC131\uD654\uB97C \uC694\uCCAD\uD558\uC138\uC694.",L"\uC5C5\uB370\uC774\uD2B8 \uC11C\uBC84\uC5D0 \uC5F0\uACB0\uD560 \uC218 \uC5C6\uC2B5\uB2C8\uB2E4.",
  L"\uC5C5\uB370\uC774\uD2B8 \uC815\uBCF4\uB97C \uC77D\uC744 \uC218 \uC5C6\uC2B5\uB2C8\uB2E4.",L"\uC774\uBBF8 \uCD5C\uC2E0 \uBC84\uC804\uC785\uB2C8\uB2E4.",
  L"\uC0C8 \uBC84\uC804(%s)\uC774 \uC788\uC2B5\uB2C8\uB2E4.\n\uC9C0\uAE08 \uB2E4\uC6B4\uB85C\uB4DC\uD558\uC5EC \uC124\uCE58\uD560\uAE4C\uC694?",L"\uB2E4\uC6B4\uB85C\uB4DC \uC2E4\uD328.",
  L"\uB2E4\uC6B4\uB85C\uB4DC\uD55C \uD30C\uC77C\uC774 \uBCF4\uC548 \uAC80\uC0AC\uB97C \uD1B5\uACFC\uD558\uC9C0 \uBABB\uD574 \uC0AD\uC81C\uB418\uC5C8\uC2B5\uB2C8\uB2E4.",L"\uACF5\uC720 \uC0C1\uD0DC\uB97C \uB9CC\uB4E4 \uC218 \uC5C6\uC2B5\uB2C8\uB2E4.",
  L"\uD6C4\uD06C\uB97C \uC124\uCE58\uD560 \uC218 \uC5C6\uC2B5\uB2C8\uB2E4. \uAD00\uB9AC\uC790 \uAD8C\uD55C\uC73C\uB85C \uC2E4\uD589\uD558\uC138\uC694.",L"\uC548\uB155\uD558\uC138\uC694, Virtual Laptop Charger \uC571\uC5D0 \uB300\uD55C \uB3C4\uC6C0\uC774 \uD544\uC694\uD569\uB2C8\uB2E4" },
};
static const wchar_t *PERFLABEL[NLANG] = {
  L"Best performance while on",
  L"\u0623\u0639\u0644\u0649 \u0623\u062f\u0627\u0621 \u0648\u0647\u0648 \u0634\u063a\u0651\u0627\u0644",
  L"\u0623\u0641\u0636\u0644 \u0623\u062f\u0627\u0621 \u0623\u062b\u0646\u0627\u0621 \u0627\u0644\u062a\u0634\u063a\u064a\u0644",
  L"M\u00e1ximo rendimiento al activarse",
  L"Performances maximales si activ\u00e9",
  L"H\u00f6chstleistung wenn aktiv",
  L"Melhor desempenho quando ativo",
  L"\u041c\u0430\u043a\u0441. \u043f\u0440\u043e\u0438\u0437\u0432\u043e\u0434\u0438\u0442\u0435\u043b\u044c\u043d\u043e\u0441\u0442\u044c, \u043a\u043e\u0433\u0434\u0430 \u0432\u043a\u043b.",
  L"A\u00e7\u0131kken en y\u00fcksek performans",
  L"\u5f00\u542f\u65f6\u4f7f\u7528\u6700\u4f73\u6027\u80fd",
  L"\u30aa\u30f3\u6642\u306f\u6700\u9ad8\u30d1\u30d5\u30a9\u30fc\u30de\u30f3\u30b9",
  L"\u091a\u093e\u0932\u0942 \u0939\u094b\u0928\u0947 \u092a\u0930 \u0938\u0930\u094d\u0935\u094b\u0924\u094d\u0924\u092e \u092a\u094d\u0930\u0926\u0930\u094d\u0936\u0928",
  L"Prestazioni massime quando attivo",
  L"Performa terbaik saat aktif",
  L"\ucf1c\uc838 \uc788\uc744 \ub54c \ucd5c\uace0 \uc131\ub2a5",
};
static const wchar_t *UPDREADY[NLANG] = {
  L"Update downloaded \u2014 it installs next time you open the app.",
  L"\u0627\u062a\u0646\u0632\u0651\u0644 \u062a\u062d\u062f\u064a\u062b \u2014 \u0647\u064a\u062a\u062b\u0628\u0651\u062a \u0623\u0648\u0644 \u0645\u0627 \u062a\u0641\u062a\u062d \u0627\u0644\u0628\u0631\u0646\u0627\u0645\u062c \u062a\u0627\u0646\u064a.",
  L"\u062a\u0645 \u062a\u0646\u0632\u064a\u0644 \u062a\u062d\u062f\u064a\u062b \u2014 \u0633\u064f\u062b\u0628\u0651\u062a \u0639\u0646\u062f \u0641\u062a\u062d \u0627\u0644\u062a\u0637\u0628\u064a\u0642 \u0641\u064a \u0627\u0644\u0645\u0631\u0629 \u0627\u0644\u0642\u0627\u062f\u0645\u0629.",
  L"Actualizaci\u00f3n descargada: se instalar\u00e1 la pr\u00f3xima vez que abras la app.",
  L"Mise \u00e0 jour t\u00e9l\u00e9charg\u00e9e : elle s'installera au prochain lancement.",
  L"Update heruntergeladen \u2013 es wird beim n\u00e4chsten Start installiert.",
  L"Atualiza\u00e7\u00e3o baixada \u2014 ser\u00e1 instalada na pr\u00f3xima vez que abrir o app.",
  L"\u041e\u0431\u043d\u043e\u0432\u043b\u0435\u043d\u0438\u0435 \u0437\u0430\u0433\u0440\u0443\u0436\u0435\u043d\u043e \u2014 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u0438\u0442\u0441\u044f \u043f\u0440\u0438 \u0441\u043b\u0435\u0434\u0443\u044e\u0449\u0435\u043c \u0437\u0430\u043f\u0443\u0441\u043a\u0435.",
  L"G\u00fcncelleme indirildi \u2014 uygulamay\u0131 bir sonraki a\u00e7\u0131\u015f\u0131n\u0131zda kurulacak.",
  L"\u66f4\u65b0\u5df2\u4e0b\u8f7d \u2014 \u4e0b\u6b21\u6253\u5f00\u5e94\u7528\u65f6\u5b89\u88c5\u3002",
  L"\u66f4\u65b0\u3092\u30c0\u30a6\u30f3\u30ed\u30fc\u30c9\u3057\u307e\u3057\u305f \u2014 \u6b21\u56de\u8d77\u52d5\u6642\u306b\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb\u3055\u308c\u307e\u3059\u3002",
  L"\u0905\u092a\u0921\u0947\u091f \u0921\u093e\u0909\u0928\u0932\u094b\u0921 \u0939\u094b \u0917\u092f\u093e \u2014 \u0905\u0917\u0932\u0940 \u092c\u093e\u0930 \u0910\u092a \u0916\u094b\u0932\u0928\u0947 \u092a\u0930 \u0907\u0902\u0938\u094d\u091f\u0949\u0932 \u0939\u094b\u0917\u093e\u0964",
  L"Aggiornamento scaricato: verr\u00e0 installato al prossimo avvio.",
  L"Pembaruan diunduh \u2014 akan dipasang saat Anda membuka aplikasi lagi.",
  L"\uc5c5\ub370\uc774\ud2b8 \ub2e4\uc6b4\ub85c\ub4dc\ub428 \u2014 \ub2e4\uc74c\uc5d0 \uc571\uc744 \uc5f4 \ub54c \uc124\uce58\ub429\ub2c8\ub2e4.",
};
static int g_lang = 0; static bool g_rtl = false;
#define T(i) (STR[g_lang][i])


static HWND  hMain;
static FC_STATE *g_state;
static HMODULE g_dll;
static HANDLE  g_quitEvt, g_helper;
static HICON   icoOn, icoOff;
static wchar_t g_dir[MAX_PATH], g_ini[MAX_PATH];
static NOTIFYICONDATAW nid;
static int    g_dpi = 96, g_theme = 0;
static int    g_perfOpt = 1;   // "Best performance" option (default ON), saved to INI
static ULONG_PTR g_gdip;
static RECT   rcToggle, rcThemes, rcLang, rcUpdate, rcSupport, rcPerf, rcCredit, rcClose;
static int    g_press = 0;
typedef BOOL (*FcInstall_t)(void);
typedef void (*FcRemove_t)(void);
static FcRemove_t g_remove;
static int S(int v){ return MulDiv(v, g_dpi, 96); }
// font family for the current language: override theme font for non-Latin scripts
static const wchar_t* FF(const wchar_t*themeFont){ return LANG_FONT[g_lang]?LANG_FONT[g_lang]:themeFont; }
// message-box flags: add RTL reading order for Arabic
static UINT MBF(UINT base){ return base | (g_rtl?(MB_RTLREADING|MB_RIGHT):0); }

// ---------- state / logic ----------
static FC_STATE *create_state(void){
    SECURITY_DESCRIPTOR sd; InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION);
    SetSecurityDescriptorDacl(&sd, TRUE, NULL, FALSE);
    SECURITY_ATTRIBUTES sa={ sizeof sa,&sd,FALSE };
    HANDLE hm=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(FC_STATE),FC_MAPPING_NAME);
    if(!hm) return NULL;
    return (FC_STATE*)MapViewOfFile(hm,FILE_MAP_ALL_ACCESS,0,0,sizeof(FC_STATE));
}
static DWORD run_schtasks(const wchar_t*args){
    wchar_t cmd[1200]; wsprintfW(cmd,L"schtasks %s",args);
    STARTUPINFOW si={sizeof si}; si.dwFlags=STARTF_USESHOWWINDOW; si.wShowWindow=SW_HIDE; PROCESS_INFORMATION pi;
    if(!CreateProcessW(NULL,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi)) return (DWORD)-1;
    WaitForSingleObject(pi.hProcess,8000); DWORD c=(DWORD)-1; GetExitCodeProcess(pi.hProcess,&c);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return c;
}
static BOOL autostart_on(void){ wchar_t a[128]; wsprintfW(a,L"/Query /TN \"%s\"",TASK_NAME); return run_schtasks(a)==0; }
static void autostart_set(BOOL on){
    wchar_t a[1024];
    if(on){ wchar_t exe[MAX_PATH]; GetModuleFileNameW(NULL,exe,MAX_PATH);
        wsprintfW(a,L"/Create /TN \"%s\" /TR \"\\\"%s\\\" /tray\" /SC ONLOGON /RL HIGHEST /F",TASK_NAME,exe); }
    else wsprintfW(a,L"/Delete /TN \"%s\" /F",TASK_NAME);
    run_schtasks(a);
}
static void tray_update(void){
    nid.hIcon=g_state->enabled?icoOn:icoOff;
    wsprintfW(nid.szTip,L"%s \u2013 %s",APP_TITLE,g_state->enabled?L"ON (charger faked)":L"OFF");
    Shell_NotifyIconW(NIM_MODIFY,&nid);
}

// ---------- Windows power plan (Best performance while active) ----------
// High Performance plan GUID, and the Win10/11 "Best performance" power-mode overlay GUID.
static const GUID GUID_HIGH_PERF   = {0x8c5e7fda,0xe8bf,0x4a96,{0x9a,0x85,0xa6,0xe2,0x3a,0x8c,0x63,0x5c}};
static const GUID GUID_BEST_PERF_OV= {0xded574b5,0x45a0,0x4f42,{0x87,0x37,0x46,0x34,0x5c,0x09,0xc2,0x38}};
typedef DWORD (WINAPI *PGetOverlay_t)(GUID*);
typedef DWORD (WINAPI *PSetOverlay_t)(GUID);
static GUID  g_prevScheme; static BOOL g_prevSchemeOK=FALSE;
static GUID  g_prevOverlay; static BOOL g_prevOverlayOK=FALSE;
static BOOL  g_perfActive=FALSE;
static void perf_on(void){
    if(g_perfActive) return;
    GUID*cur=NULL;
    if(PowerGetActiveScheme(NULL,&cur)==ERROR_SUCCESS && cur){ g_prevScheme=*cur; g_prevSchemeOK=TRUE; LocalFree(cur); }
    PowerSetActiveScheme(NULL,&GUID_HIGH_PERF);
    HMODULE pp=GetModuleHandleW(L"powrprof.dll"); if(!pp) pp=LoadLibraryW(L"powrprof.dll");
    if(pp){ PGetOverlay_t gg=(PGetOverlay_t)GetProcAddress(pp,"PowerGetEffectiveOverlayScheme");
        PSetOverlay_t ss=(PSetOverlay_t)GetProcAddress(pp,"PowerSetActiveOverlayScheme");
        if(gg){ GUID ov; if(gg(&ov)==ERROR_SUCCESS){ g_prevOverlay=ov; g_prevOverlayOK=TRUE; } }
        if(ss) ss(GUID_BEST_PERF_OV); }
    g_perfActive=TRUE;
}
static void perf_restore(void){
    if(!g_perfActive) return;
    if(g_prevSchemeOK) PowerSetActiveScheme(NULL,(GUID*)&g_prevScheme);
    if(g_prevOverlayOK){ HMODULE pp=GetModuleHandleW(L"powrprof.dll");
        if(pp){ PSetOverlay_t ss=(PSetOverlay_t)GetProcAddress(pp,"PowerSetActiveOverlayScheme"); if(ss) ss(g_prevOverlay); } }
    g_perfActive=FALSE;
}
// active only when the fake is ON and the option is enabled
static void perf_sync(void){ if(g_state && g_state->enabled && g_perfOpt) perf_on(); else perf_restore(); }

// ---------- OTA updater ----------
static int parse_ver(const wchar_t*s){ int a=0,b=0,c=0; while(*s&&(*s<L'0'||*s>L'9'))s++; swscanf(s,L"%d.%d.%d",&a,&b,&c); return a*10000+b*100+c; }
static BOOL http_get_text(const wchar_t*url,char*buf,int cap){
    HINTERNET s=InternetOpenW(L"VirtualLaptopCharger",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0); if(!s) return FALSE;
    HINTERNET u=InternetOpenUrlW(s,url,NULL,0,INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_SECURE,0);
    BOOL ok=FALSE; int n=0; DWORD r=0;
    if(u){ while(n<cap-1&&InternetReadFile(u,buf+n,cap-1-n,&r)&&r){ n+=r; } buf[n]=0; ok=(n>0); InternetCloseHandle(u);} 
    InternetCloseHandle(s); return ok;
}
static BOOL http_get_file(const wchar_t*url,const wchar_t*path){
    HINTERNET s=InternetOpenW(L"VirtualLaptopCharger",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0); if(!s) return FALSE;
    HINTERNET u=InternetOpenUrlW(s,url,NULL,0,INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_SECURE,0);
    BOOL ok=FALSE;
    if(u){ HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f!=INVALID_HANDLE_VALUE){ char b[16384]; DWORD r=0,w=0; ok=TRUE;
            while(InternetReadFile(u,b,sizeof b,&r)&&r){ if(!WriteFile(f,b,r,&w,NULL)){ok=FALSE;break;} }
            CloseHandle(f);} InternetCloseHandle(u);} 
    InternetCloseHandle(s); return ok;
}
static BOOL sha256_file(const wchar_t*path,wchar_t*outHex){
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL); if(f==INVALID_HANDLE_VALUE) return FALSE;
    HCRYPTPROV hp=0; HCRYPTHASH hh=0; BOOL ok=FALSE;
    if(CryptAcquireContextW(&hp,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)&&CryptCreateHash(hp,CALG_SHA_256,0,0,&hh)){
        BYTE b[16384]; DWORD r=0; ok=TRUE;
        while(ReadFile(f,b,sizeof b,&r,NULL)&&r){ if(!CryptHashData(hh,b,r,0)){ok=FALSE;break;} }
        if(ok){ BYTE d[32]; DWORD dl=32; if(CryptGetHashParam(hh,HP_HASHVAL,d,&dl,0)){ for(DWORD i=0;i<dl;i++) wsprintfW(outHex+i*2,L"%02x",d[i]); } else ok=FALSE; }
    }
    if(hh)CryptDestroyHash(hh); if(hp)CryptReleaseContext(hp,0); CloseHandle(f); return ok;
}
static BOOL json_str(const char*j,const char*key,wchar_t*out,int cap){
    char pat[64]; wsprintfA(pat,"\"%s\"",key); const char*p=strstr(j,pat); if(!p) return FALSE;
    p=strchr(p+strlen(pat),':'); if(!p) return FALSE; p++; while(*p==' '||*p=='\"')p++;
    int n=0; while(*p&&*p!='\"'&&*p!=','&&*p!='}'&&n<cap-1) out[n++]=(wchar_t)(unsigned char)*p++; out[n]=0;
    while(n>0&&out[n-1]==' ')out[--n]=0; return n>0;
}
static void pending_path(wchar_t*out){ GetTempPathW(MAX_PATH,out); lstrcatW(out,L"VirtualLaptopChargerUpdate.exe"); }
static void tray_balloon(const wchar_t*txt){
    nid.uFlags|=NIF_INFO; lstrcpynW(nid.szInfo,txt,256); lstrcpynW(nid.szInfoTitle,APP_TITLE,64);
    nid.dwInfoFlags=NIIF_INFO; Shell_NotifyIconW(NIM_MODIFY,&nid); nid.uFlags&=~NIF_INFO;
}
// manual=TRUE: user clicked, interactive. manual=FALSE: silent background check -> download + verify + stage.
static void check_updates(BOOL manual){
    wchar_t murl[512]; GetPrivateProfileStringW(L"Update",L"ManifestUrl",L"https://raw.githubusercontent.com/ahmadadelz1/fake-charger/main/version.json",murl,512,g_ini);
    if(!murl[0]){ if(manual) MessageBoxW(hMain,T(S_UNONE),APP_TITLE,MBF(MB_ICONINFORMATION)); return; }
    char buf[8192]; if(!http_get_text(murl,buf,sizeof buf)){ if(manual) MessageBoxW(hMain,T(S_UNONET),APP_TITLE,MBF(MB_ICONWARNING)); return; }
    wchar_t ver[64],url[512],sha[128]={0};
    if(!json_str(buf,"version",ver,64)||!json_str(buf,"url",url,512)){ if(manual) MessageBoxW(hMain,T(S_UBAD),APP_TITLE,MBF(MB_ICONWARNING)); return; }
    json_str(buf,"sha256",sha,128);
    if(parse_ver(ver)<=APP_VERNUM){ if(manual) MessageBoxW(hMain,T(S_ULATEST),APP_TITLE,MBF(MB_ICONINFORMATION));
        else WritePrivateProfileStringW(L"Update",L"PendingVer",NULL,g_ini); return; }
    wchar_t path[MAX_PATH]; pending_path(path);
    if(!manual){                                   // silent: download in the background, stage for next launch
        wchar_t pv[64]; GetPrivateProfileStringW(L"Update",L"PendingVer",L"",pv,64,g_ini);
        if(!lstrcmpW(pv,ver)){ wchar_t got[80]; if(sha256_file(path,got)&&(!sha[0]||!lstrcmpiW(got,sha))) return; } // already have it
        if(!http_get_file(url,path)) return;                                   // offline / failed -> quiet
        if(sha[0]){ wchar_t got[80]; if(!sha256_file(path,got)||lstrcmpiW(got,sha)){ DeleteFileW(path); return; } }
        WritePrivateProfileStringW(L"Update",L"PendingVer",ver,g_ini);
        WritePrivateProfileStringW(L"Update",L"PendingSha",sha,g_ini);
        tray_balloon(UPDREADY[g_lang]);                                        // non-blocking "ready" note
        return;
    }
    wchar_t msg[320]; wsprintfW(msg,T(S_UAVAIL),ver);
    if(MessageBoxW(hMain,msg,APP_TITLE,MBF(MB_YESNO|MB_ICONQUESTION))!=IDYES) return;
    if(!http_get_file(url,path)){ MessageBoxW(hMain,T(S_UDLFAIL),APP_TITLE,MBF(MB_ICONERROR)); return; }
    if(sha[0]){ wchar_t got[80]; if(!sha256_file(path,got)||lstrcmpiW(got,sha)!=0){ DeleteFileW(path);
        MessageBoxW(hMain,T(S_UBADHASH),APP_TITLE,MBF(MB_ICONERROR)); return; } }
    ShellExecuteW(NULL,L"open",path,NULL,NULL,SW_SHOWNORMAL);   // installer handles stopping/replacing
    DestroyWindow(hMain);
}
static DWORD WINAPI update_thread(LPVOID p){ check_updates((BOOL)(UINT_PTR)p); return 0; }
// at launch: if a verified newer installer is staged, run it silently and exit; else clean up. returns TRUE if launching.
static BOOL apply_pending_update(void){
    wchar_t pv[64]; GetPrivateProfileStringW(L"Update",L"PendingVer",L"",pv,64,g_ini);
    if(!pv[0]) return FALSE;
    wchar_t path[MAX_PATH]; pending_path(path);
    if(parse_ver(pv)>APP_VERNUM){
        wchar_t sha[128]; GetPrivateProfileStringW(L"Update",L"PendingSha",L"",sha,128,g_ini);
        wchar_t got[80];
        if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES && sha256_file(path,got) && (!sha[0]||!lstrcmpiW(got,sha))){
            ShellExecuteW(NULL,L"open",path,L"/S",NULL,SW_SHOWNORMAL);   // silent install; installer relaunches the app
            return TRUE;
        }
        WritePrivateProfileStringW(L"Update",L"PendingVer",NULL,g_ini);      // corrupt/missing -> re-download later
        return FALSE;
    }
    WritePrivateProfileStringW(L"Update",L"PendingVer",NULL,g_ini);          // already up to date -> clean up
    WritePrivateProfileStringW(L"Update",L"PendingSha",NULL,g_ini);
    DeleteFileW(path);
    return FALSE;
}

// ---------- rendering ----------
static const int PAD=20, PW=384, PH=400, ROWH=30;
static void roundRect(GraphicsPath&p,Rect r,int d){ p.Reset(); if(d<1){p.AddRectangle(r);p.CloseFigure();return;}
    if(d>r.Width)d=r.Width; if(d>r.Height)d=r.Height;
    p.AddArc(r.X,r.Y,d,d,180,90); p.AddArc(r.X+r.Width-d,r.Y,d,d,270,90);
    p.AddArc(r.X+r.Width-d,r.Y+r.Height-d,d,d,0,90); p.AddArc(r.X,r.Y+r.Height-d,d,d,90,90); p.CloseFigure(); }
static void text(Graphics&g,const wchar_t*s,Font&f,Color c,int x,int y,int w,StringAlignment al,RectF*mo=NULL){
    SolidBrush b(c); StringFormat sf; int flags=StringFormatFlagsNoWrap;
    if(g_rtl){ flags|=StringFormatFlagsDirectionRightToLeft;
        if(al==StringAlignmentNear)al=StringAlignmentFar; else if(al==StringAlignmentFar)al=StringAlignmentNear; }
    sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentNear); sf.SetFormatFlags(flags);
    RectF box((REAL)x,(REAL)y,(REAL)w,120.0f); g.DrawString(s,-1,&f,box,&sf,&b);
    if(mo){ RectF bb; g.MeasureString(s,-1,&f,box,&sf,&bb); *mo=bb; } }
static void center(Graphics&g,const wchar_t*s,Font&f,Color c,Rect r){
    SolidBrush b(c); StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter);
    if(g_rtl) sf.SetFormatFlags(StringFormatFlagsDirectionRightToLeft);
    RectF box((REAL)r.X,(REAL)r.Y,(REAL)r.Width,(REAL)r.Height); g.DrawString(s,-1,&f,box,&sf,&b); }

static void draw_button(Graphics&g,const Theme&t,Rect r,const wchar_t*label,Font&f){
    GraphicsPath p;
    if(t.btnHardShadow){ GraphicsPath sh; roundRect(sh,Rect(r.X+S(t.hardOff),r.Y+S(t.hardOff),r.Width,r.Height),S(t.btnRadius));
        SolidBrush sb(t.hardCol); g.FillPath(&sb,&sh); }
    roundRect(p,r,S(t.btnRadius));
    LinearGradientBrush bb(r,t.btnTop,t.btnBot,LinearGradientModeVertical); g.FillPath(&bb,&p);
    if(((Color)t.btnBorder).GetA()>0){ Pen pe(t.btnBorder, t.hardShadow?2.4f:1.0f); g.DrawPath(&pe,&p); }
    center(g,label,f,t.btnText,r);
}

static void render(void){
    const Theme&t=THEMES[g_theme];
    int W=S(PW+2*PAD), H=S(PH+2*PAD);
    HDC screen=GetDC(NULL); HDC mem=CreateCompatibleDC(screen);
    BITMAPINFO bi={0}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth=W; bi.bmiHeader.biHeight=-H;
    bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
    void*bits=NULL; HBITMAP dib=CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&bits,NULL,0); HGDIOBJ oldb=SelectObject(mem,dib);
    {
        Graphics g(mem); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.Clear(Color(0,0,0,0));
        Rect panel(S(PAD),S(PAD),S(PW),S(PH)); GraphicsPath pp;
        if(t.hardShadow){ GraphicsPath hs; roundRect(hs,Rect(panel.X+S(t.hardOff),panel.Y+S(t.hardOff),panel.Width,panel.Height),S(t.radius));
            SolidBrush sb(t.hardCol); g.FillPath(&sb,&hs); }
        for(int i=S(t.softShadow); i>=1; i-=2){ Rect sr(panel.X-i,panel.Y-i+S(3),panel.Width+2*i,panel.Height+2*i);
            roundRect(pp,sr,S(t.radius)+i); int a=5+(S(t.softShadow)-i); if(a>55)a=55; SolidBrush sb(Color(a,0,0,0)); g.FillPath(&sb,&pp); }
        roundRect(pp,panel,S(t.radius));
        LinearGradientBrush bg(Rect(panel.X,panel.Y,panel.Width,panel.Height),t.pTop,t.pBot,LinearGradientModeVertical); g.FillPath(&bg,&pp);
        if(t.sheen){ Rect sheen(panel.X,panel.Y,panel.Width,panel.Height/2); GraphicsPath sp; roundRect(sp,panel,S(t.radius));
            Region clip(&sp); g.SetClip(&clip); LinearGradientBrush gl(sheen,Color(26,255,255,255),Color(0,255,255,255),LinearGradientModeVertical);
            g.FillRectangle(&gl,sheen); g.ResetClip(); }
        if(t.borderW>0){ Pen bd(t.border,t.borderW*S(1)); g.DrawPath(&bd,&pp); }

        int cx=S(PAD)+S(18), cw=S(PW)-S(36);
        Font fTitle(FF(t.fMain),(REAL)S(15),FontStyleBold,UnitPixel);
        Font fVer(FF(t.fMain),(REAL)S(10),FontStyleRegular,UnitPixel);
        Font fBig(FF(t.fBtn),(REAL)S(16),t.bold?FontStyleBold:FontStyleRegular,UnitPixel);
        Font fBody(FF(t.fMain),(REAL)S(13),FontStyleRegular,UnitPixel);
        Font fBtn(FF(t.fBtn),(REAL)S(12),t.bold?FontStyleBold:FontStyleRegular,UnitPixel);
        Font fLink(FF(t.fMain),(REAL)S(12),FontStyleUnderline,UnitPixel);

        int y=S(PAD)+S(14);
        text(g,APP_TITLE,fTitle,t.titleCol,cx,y,cw-S(26),StringAlignmentNear);
        text(g,APP_VER,fVer,t.textMuted,cx,y+S(2),cw-S(26),StringAlignmentFar);
        int clo=S(PAD)+S(PW)-S(30); rcClose={clo,S(PAD)+S(8),clo+S(22),S(PAD)+S(28)};
        center(g,L"\u2715",fBody,t.closeCol,Rect(clo,S(PAD)+S(8),S(22),S(20)));

        BOOL on=g_state->enabled;
        Rect pill(cx,S(PAD)+S(42),cw,S(56)); rcToggle={pill.X,pill.Y,pill.X+pill.Width,pill.Y+pill.Height};
        GraphicsPath tp;
        if(on && ((Color)t.glow).GetA()>0){ for(int i=S(10);i>=2;i-=2){ Rect gr(pill.X-i,pill.Y-i,pill.Width+2*i,pill.Height+2*i);
            roundRect(tp,gr,S(t.btnRadius)+i); Color gc=t.glow; SolidBrush gb(Color(14+(S(10)-i)*2,gc.GetR(),gc.GetG(),gc.GetB())); g.FillPath(&gb,&tp); } }
        if(t.hardShadow){ GraphicsPath hs; roundRect(hs,Rect(pill.X+S(t.hardOff),pill.Y+S(t.hardOff),pill.Width,pill.Height),S(t.btnRadius));
            SolidBrush sb(t.hardCol); g.FillPath(&sb,&hs); }
        roundRect(tp,pill,S(t.btnRadius));
        LinearGradientBrush pb(pill, on?t.onA:t.offA, on?t.onB:t.offB, LinearGradientModeVertical); g.FillPath(&pb,&tp);
        { Pen pe(t.hardShadow?t.border:Color(60,255,255,255), t.hardShadow?2.4f:1.0f); if(t.hardShadow||((Color)t.border).GetA()>0) g.DrawPath(&pe,&tp); }
        { wchar_t pt[160]; if(on) wsprintfW(pt,L"\u26A1  %s",T(S_TOGON)); else lstrcpyW(pt,T(S_TOGOFF));
          center(g, pt, fBig, t.onText, pill); }

        SYSTEM_POWER_STATUS ps; GetSystemPowerStatus(&ps); wchar_t rb[200];
        wsprintfW(rb,T(S_REAL),ps.ACLineStatus==1?T(S_AC):T(S_BAT),ps.BatteryLifePercent==255?0:ps.BatteryLifePercent);
        int sy=S(PAD)+S(110);
        if(on){ text(g,T(S_ON1),fBody,t.textMain,cx,sy,cw,StringAlignmentNear);
            text(g,rb,fBody,t.textReal,cx,sy+S(26),cw,StringAlignmentNear); }
        else { text(g,T(S_OFF1),fBody,t.textMain,cx,sy,cw,StringAlignmentNear);
            text(g,T(S_OFF2),fBody,t.textMuted,cx,sy+S(26),cw,StringAlignmentNear);
            text(g,rb,fBody,t.textReal,cx,sy+S(52),cw,StringAlignmentNear); }

        // "Best performance" option checkbox
        int cy=S(PAD)+S(188), bs=S(18);
        int bx = g_rtl ? (cx+cw-bs) : cx;
        rcPerf={cx,cy-S(3),cx+cw,cy+bs+S(5)};
        { GraphicsPath cbp; roundRect(cbp,Rect(bx,cy,bs,bs),S(3));
          if(g_perfOpt){ SolidBrush fb(t.btnTop); g.FillPath(&fb,&cbp); }
          Pen cpe(((Color)t.btnBorder).GetA()>0?t.btnBorder:t.textMuted, t.hardShadow?2.2f:1.2f); g.DrawPath(&cpe,&cbp);
          if(g_perfOpt) center(g,L"✓",fBtn,t.btnText,Rect(bx,cy-S(1),bs,bs));
          int lx = g_rtl ? cx : (cx+bs+S(8));
          text(g,PERFLABEL[g_lang],fBody,t.textMain,lx,cy-S(1),cw-bs-S(8),StringAlignmentNear); }

        // buttons: row1 [Themes][Language], row2 [Check for updates], row3 [Request feature or assistance]
        int r1=S(PAD)+S(222), bh=S(32), gap=S(10), bw=(cw-gap)/2;
        rcThemes={cx,r1,cx+bw,r1+bh}; rcLang={cx+bw+gap,r1,cx+cw,r1+bh};
        draw_button(g,t,Rect(cx,r1,bw,bh),T(S_THEMES),fBtn);
        draw_button(g,t,Rect(cx+bw+gap,r1,bw,bh),T(S_LANG),fBtn);
        int r2=r1+bh+S(12); rcUpdate={cx,r2,cx+cw,r2+bh};
        draw_button(g,t,Rect(cx,r2,cw,bh),T(S_UPD),fBtn);
        int r3=r2+bh+S(12); rcSupport={cx,r3,cx+cw,r3+bh};
        draw_button(g,t,Rect(cx,r3,cw,bh),T(S_SUP),fBtn);

        RectF lm; int ly=r3+bh+S(12);
        text(g,T(S_CREDIT),fLink,t.linkCol,cx,ly,cw,StringAlignmentNear,&lm);
        if(g_rtl) rcCredit={cx+cw-(int)lm.Width-S(6),ly-S(2),cx+cw,ly+(int)lm.Height+S(4)};
        else      rcCredit={cx,ly-S(2),cx+(int)lm.Width+S(6),ly+(int)lm.Height+S(4)};
    }
    RECT wr; GetWindowRect(hMain,&wr); POINT src={0,0}; SIZE sz={W,H}; POINT dst={wr.left,wr.top};
    BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(hMain,screen,&dst,&sz,mem,&src,0,&bf,ULW_ALPHA);
    SelectObject(mem,oldb); DeleteObject(dib); DeleteDC(mem); ReleaseDC(NULL,screen);
}

static void place_window(int x,int y){ SetWindowPos(hMain,HWND_TOPMOST,x,y,S(PW+2*PAD),S(PH+2*PAD),SWP_NOACTIVATE); }
static void show_window(BOOL s){ ShowWindow(hMain,s?SW_SHOW:SW_HIDE); if(s){ SetForegroundWindow(hMain); render(); } }
static void do_toggle(void){ InterlockedExchange(&g_state->enabled,!g_state->enabled);
    perf_sync();
    WritePrivateProfileStringW(L"App",L"Enabled",g_state->enabled?L"1":L"0",g_ini); render(); tray_update(); }
static void toggle_perf_opt(void){ g_perfOpt=!g_perfOpt;
    WritePrivateProfileStringW(L"App",L"Perf",g_perfOpt?L"1":L"0",g_ini); perf_sync(); render(); }
static void do_quit(void){ InterlockedExchange(&g_state->enabled,0); DestroyWindow(hMain); }
static void set_theme(int i){ g_theme=(i%NTHEMES+NTHEMES)%NTHEMES; wchar_t n[8]; wsprintfW(n,L"%d",g_theme);
    WritePrivateProfileStringW(L"App",L"Theme",n,g_ini); render(); }
static void set_lang(int i){ g_lang=(i%NLANG+NLANG)%NLANG; g_rtl=LANG_RTL[g_lang];
    wchar_t n[8]; wsprintfW(n,L"%d",g_lang); WritePrivateProfileStringW(L"App",L"Lang",n,g_ini);
    tray_update(); render(); }
static void open_whatsapp(void){
    // wa.me link with the localized welcome text, URL-encoded as UTF-8
    char u8[1024]; int n=WideCharToMultiByte(CP_UTF8,0,T(S_WA),-1,u8,sizeof u8,NULL,NULL);
    wchar_t url[2048]; wsprintfW(url,L"https://wa.me/%s?text=",WA_PHONE); int ul=lstrlenW(url);
    const char*hex="0123456789ABCDEF";
    for(int i=0;i<n-1&&ul<2040;i++){ unsigned char ch=(unsigned char)u8[i];
        if((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='-'||ch=='_'||ch=='.'||ch=='~') url[ul++]=(wchar_t)ch;
        else { url[ul++]=L'%'; url[ul++]=(wchar_t)hex[ch>>4]; url[ul++]=(wchar_t)hex[ch&15]; } }
    url[ul]=0; ShellExecuteW(NULL,L"open",url,NULL,NULL,SW_SHOWNORMAL);
}

static void theme_menu(void){
    POINT pt; GetCursorPos(&pt); HMENU m=CreatePopupMenu();
    for(int i=0;i<NTHEMES;i++) AppendMenuW(m,MF_STRING|(i==g_theme?MF_CHECKED:0),IM_THEME0+i,THEMES[i].name);
    SetForegroundWindow(hMain);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_LEFTBUTTON,pt.x,pt.y,0,hMain,NULL); DestroyMenu(m);
    if(c>=IM_THEME0&&c<IM_THEME0+NTHEMES) set_theme(c-IM_THEME0);
}
static void lang_menu(void){
    POINT pt; GetCursorPos(&pt); HMENU m=CreatePopupMenu();
    for(int i=0;i<NLANG;i++) AppendMenuW(m,MF_STRING|(i==g_lang?MF_CHECKED:0),IM_LANG0+i,LANGNAME[i]);
    SetForegroundWindow(hMain);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_LEFTBUTTON,pt.x,pt.y,0,hMain,NULL); DestroyMenu(m);
    if(c>=IM_LANG0&&c<IM_LANG0+NLANG) set_lang(c-IM_LANG0);
}
static void tray_menu(void){
    POINT pt; GetCursorPos(&pt); HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING|(g_state->enabled?MF_CHECKED:0),IM_TOGGLE,T(S_TTOG));
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING|(autostart_on()?MF_CHECKED:0),IM_AUTO,T(S_TAUTO));
    AppendMenuW(m,MF_STRING,IM_SHOW,T(S_TSHOW));
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING,IM_QUIT,T(S_TQUIT));
    SetForegroundWindow(hMain);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hMain,NULL); DestroyMenu(m);
    switch(c){ case IM_TOGGLE: do_toggle(); break; case IM_AUTO: autostart_set(!autostart_on()); break;
        case IM_SHOW: show_window(TRUE); break; case IM_QUIT: do_quit(); break; }
}
static int hit(POINT p){ if(PtInRect(&rcClose,p))return 7; if(PtInRect(&rcToggle,p))return 1;
    if(PtInRect(&rcThemes,p))return 2; if(PtInRect(&rcLang,p))return 3; if(PtInRect(&rcUpdate,p))return 4;
    if(PtInRect(&rcSupport,p))return 5; if(PtInRect(&rcCredit,p))return 6; if(PtInRect(&rcPerf,p))return 8; return 0; }

static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN:{ POINT p={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; g_press=hit(p);
        if(!g_press){ ReleaseCapture(); SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0);} return 0; }
    case WM_LBUTTONUP:{ POINT p={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; int hh=hit(p);
        if(g_press&&hh==g_press){ switch(g_press){
            case 1: do_toggle(); break;
            case 2: theme_menu(); break;
            case 3: lang_menu(); break;
            case 4: CreateThread(NULL,0,update_thread,(LPVOID)(UINT_PTR)TRUE,0,NULL); break;
            case 5: open_whatsapp(); break;
            case 6: ShellExecuteW(NULL,L"open",CREDIT_URL,NULL,NULL,SW_SHOWNORMAL); break;
            case 7: show_window(FALSE); break;
            case 8: toggle_perf_opt(); break; } }
        g_press=0; return 0; }
    case WM_SETCURSOR:{ POINT p; GetCursorPos(&p); ScreenToClient(h,&p); SetCursor(LoadCursorW(NULL,hit(p)?IDC_HAND:IDC_ARROW)); return TRUE; }
    case WM_TRAY: if(LOWORD(l)==WM_LBUTTONUP||LOWORD(l)==WM_LBUTTONDBLCLK) show_window(TRUE); else if(LOWORD(l)==WM_RBUTTONUP) tray_menu(); return 0;
    case WM_TIMER: if(IsWindowVisible(h)) render(); else tray_update(); return 0;
    case WM_EXITSIZEMOVE:{ RECT wr; GetWindowRect(h,&wr); wchar_t n[16];
        wsprintfW(n,L"%ld",wr.left); WritePrivateProfileStringW(L"App",L"X",n,g_ini);
        wsprintfW(n,L"%ld",wr.top);  WritePrivateProfileStringW(L"App",L"Y",n,g_ini); return 0; }
    case WM_DESTROY: perf_restore(); Shell_NotifyIconW(NIM_DELETE,&nid); if(g_remove)g_remove();
        if(g_quitEvt)SetEvent(g_quitEvt); if(g_helper)WaitForSingleObject(g_helper,3000); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}

int WINAPI wWinMain(HINSTANCE hi,HINSTANCE p,LPWSTR cmd,int show){
    (void)p; BOOL tray_start=(cmd&&wcsstr(cmd,L"/tray"));
    CreateMutexW(NULL,TRUE,FC_MUTEX_NAME);
    if(GetLastError()==ERROR_ALREADY_EXISTS){ HWND ex=FindWindowW(L"VirtualLaptopChargerGlass",NULL); if(ex){ShowWindow(ex,SW_SHOW);SetForegroundWindow(ex);} return 0; }
    GetModuleFileNameW(NULL,g_dir,MAX_PATH); *wcsrchr(g_dir,L'\\')=0; wsprintfW(g_ini,L"%s\\VirtualLaptopCharger.ini",g_dir);

    if(apply_pending_update()) return 0;      // a verified update is staged -> install it silently and exit
    g_lang=GetPrivateProfileIntW(L"App",L"Lang",0,g_ini); if(g_lang<0||g_lang>=NLANG)g_lang=0; g_rtl=LANG_RTL[g_lang];
    g_state=create_state(); if(!g_state){ MessageBoxW(NULL,T(S_ESTATE),APP_TITLE,MBF(MB_ICONERROR)); return 1; }
    g_state->enabled=1;                       // always start ON (global)
    g_perfOpt=GetPrivateProfileIntW(L"App",L"Perf",1,g_ini)?1:0;
    perf_sync();                              // apply Best performance if enabled
    g_theme=GetPrivateProfileIntW(L"App",L"Theme",0,g_ini); if(g_theme<0||g_theme>=NTHEMES)g_theme=0;

    wchar_t dll[MAX_PATH]; wsprintfW(dll,L"%s\\VirtualLaptopChargerHook64.dll",g_dir); g_dll=LoadLibraryW(dll); BOOL ok64=FALSE;
    if(g_dll){ FcInstall_t inst=(FcInstall_t)GetProcAddress(g_dll,"FcInstallHook"); g_remove=(FcRemove_t)GetProcAddress(g_dll,"FcRemoveHook"); if(inst)ok64=inst(); }
    g_quitEvt=CreateEventW(NULL,TRUE,FALSE,FC_QUIT_EVENT);
    wchar_t hp[MAX_PATH]; wsprintfW(hp,L"%s\\VirtualLaptopChargerHelper32.exe",g_dir);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(CreateProcessW(hp,NULL,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi)){ g_helper=pi.hProcess; CloseHandle(pi.hThread); }
    if(!ok64) MessageBoxW(NULL,T(S_EHOOK),APP_TITLE,MBF(MB_ICONWARNING));

    GdiplusStartupInput gi; GdiplusStartup(&g_gdip,&gi,NULL);
    icoOn=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(1),IMAGE_ICON,0,0,LR_DEFAULTSIZE);
    icoOff=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(2),IMAGE_ICON,0,0,LR_DEFAULTSIZE);
    WNDCLASSW wc={0}; wc.lpfnWndProc=WndProc; wc.hInstance=hi; wc.lpszClassName=L"VirtualLaptopChargerGlass";
    wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hIcon=icoOn; RegisterClassW(&wc);
    hMain=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,wc.lpszClassName,APP_TITLE,WS_POPUP,0,0,10,10,NULL,NULL,hi,NULL);
    { HDC dc=GetDC(hMain); g_dpi=GetDeviceCaps(dc,LOGPIXELSY); ReleaseDC(hMain,dc); }
    int x=GetPrivateProfileIntW(L"App",L"X",120,g_ini), y=GetPrivateProfileIntW(L"App",L"Y",120,g_ini); place_window(x,y);

    nid.cbSize=sizeof nid; nid.hWnd=hMain; nid.uID=1; nid.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP; nid.uCallbackMessage=WM_TRAY; nid.hIcon=icoOn;
    lstrcpyW(nid.szTip,APP_TITLE); Shell_NotifyIconW(NIM_ADD,&nid);
    if(!tray_start){ ShowWindow(hMain,SW_SHOW); render(); } else tray_update();
    SetTimer(hMain,TIMER_TICK,1200,NULL);
    CreateThread(NULL,0,update_thread,(LPVOID)(UINT_PTR)FALSE,0,NULL);   // silent auto-check

    MSG msg; while(GetMessageW(&msg,NULL,0,0)){ TranslateMessage(&msg); DispatchMessageW(&msg); }
    GdiplusShutdown(g_gdip); return 0;
}

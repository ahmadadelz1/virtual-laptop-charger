// Fake Charger - global charger faker with switchable UI themes, WhatsApp support, and an
// over-the-air updater. Borderless per-pixel-translucent window rendered with GDI+.
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <windowsx.h>
#include <wininet.h>
#include <wincrypt.h>
#include <string.h>
#include <stdio.h>
#include <gdiplus.h>
#include "shared.h"
using namespace Gdiplus;

#define APP_TITLE   L"Fake Charger"
#define APP_VER     L"v6.2"
#define APP_VERNUM  60200               // 6.0.0  -> major*10000+minor*100+patch
#define CREDIT_TEXT L"Developed by Dr Ahmad Adel"
#define CREDIT_URL  L"https://www.facebook.com/AhmadAdelZ1/"
#define WA_URL      L"https://wa.me/201000225717?text=Hello%2C%20I%20need%20assistance%20with%20Fake%20Charger%20App"
#define TASK_NAME   L"FakeCharger"
#define WM_TRAY     (WM_APP + 1)
#define TIMER_TICK  1
#define IM_TOGGLE 2001
#define IM_AUTO 2002
#define IM_SHOW 2003
#define IM_FOLDER 2004
#define IM_QUIT 2005
#define IM_THEME0 2100   // theme ids IM_THEME0+index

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
    Color(255,236,240,241),Color(255,178,190,195),Color(255,178,190,195),Color(255,255,255,255),Color(255,116,185,255),Color(255,210,215,220),Color(255,236,240,241),
    L"Segoe UI",L"Segoe UI",true },
  // 1 Neubrutalism
  { L"Neubrutalism",
    Color(255,255,226,75), Color(255,255,226,75), Color(255,0,0,0),3.0f,8, 0,true,8,Color(255,0,0,0), false,
    Color(255,166,255,0),Color(255,166,255,0), Color(255,230,230,230),Color(255,230,230,230), Color(0,0,0,0),
    Color(255,255,255,255),Color(255,255,255,255),Color(255,0,0,0),Color(255,0,0,0),10,true,
    Color(255,20,20,20),Color(255,70,70,70),Color(255,70,70,70),Color(255,0,0,0),Color(255,20,20,200),Color(255,0,0,0),Color(255,0,0,0),
    L"Segoe UI Black",L"Segoe UI Semibold",true },
  // 2 Brutalist
  { L"Brutalist",
    Color(255,12,12,12), Color(255,12,12,12), Color(255,240,240,240),2.0f,0, 0,false,0,Color(0,0,0,0), false,
    Color(255,0,255,102),Color(255,0,255,102), Color(255,40,40,40),Color(255,40,40,40), Color(0,0,0,0),
    Color(255,12,12,12),Color(255,12,12,12),Color(255,240,240,240),Color(255,240,240,240),0,false,
    Color(255,240,240,240),Color(255,160,160,160),Color(255,160,160,160),Color(255,0,0,0),Color(255,0,255,102),Color(255,240,240,240),Color(255,240,240,240),
    L"Consolas",L"Consolas",true },
  // 3 Material
  { L"Material",
    Color(255,24,24,26), Color(255,18,18,20), Color(40,255,255,255),0.0f,10, 18,false,0,Color(0,0,0,0), false,
    Color(255,0,230,118),Color(255,0,190,100), Color(255,66,66,72),Color(255,48,48,54), Color(120,0,230,118),
    Color(255,46,46,52),Color(255,40,40,46),Color(50,255,255,255),Color(255,18,18,20),8,false,
    Color(255,240,240,244),Color(255,160,164,172),Color(255,150,154,164),Color(255,18,18,20),Color(255,0,230,170),Color(255,210,212,218),Color(255,0,230,118),
    L"Segoe UI",L"Segoe UI",true },
};
static const int NTHEMES = sizeof(THEMES)/sizeof(THEMES[0]);

static HWND  hMain;
static FC_STATE *g_state;
static HMODULE g_dll;
static HANDLE  g_quitEvt, g_helper;
static HICON   icoOn, icoOff;
static wchar_t g_dir[MAX_PATH], g_ini[MAX_PATH];
static NOTIFYICONDATAW nid;
static int    g_dpi = 96, g_theme = 0;
static ULONG_PTR g_gdip;
static RECT   rcToggle, rcThemes, rcUpdate, rcSupport, rcCredit, rcClose;
static int    g_press = 0;
typedef BOOL (*FcInstall_t)(void);
typedef void (*FcRemove_t)(void);
static FcRemove_t g_remove;
static int S(int v){ return MulDiv(v, g_dpi, 96); }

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
    wsprintfW(nid.szTip,L"%s \x2013 %s",APP_TITLE,g_state->enabled?L"ON (charger faked)":L"OFF");
    Shell_NotifyIconW(NIM_MODIFY,&nid);
}

// ---------- OTA updater ----------
static int parse_ver(const wchar_t*s){ int a=0,b=0,c=0; while(*s&&(*s<L'0'||*s>L'9'))s++; swscanf(s,L"%d.%d.%d",&a,&b,&c); return a*10000+b*100+c; }
static BOOL http_get_text(const wchar_t*url,char*buf,int cap){
    HINTERNET s=InternetOpenW(L"FakeCharger",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0); if(!s) return FALSE;
    HINTERNET u=InternetOpenUrlW(s,url,NULL,0,INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_SECURE,0);
    BOOL ok=FALSE; int n=0; DWORD r=0;
    if(u){ while(n<cap-1&&InternetReadFile(u,buf+n,cap-1-n,&r)&&r){ n+=r; } buf[n]=0; ok=(n>0); InternetCloseHandle(u);} 
    InternetCloseHandle(s); return ok;
}
static BOOL http_get_file(const wchar_t*url,const wchar_t*path){
    HINTERNET s=InternetOpenW(L"FakeCharger",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0); if(!s) return FALSE;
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
static void check_updates(BOOL manual){
    wchar_t murl[512]; GetPrivateProfileStringW(L"Update",L"ManifestUrl",L"https://raw.githubusercontent.com/ahmadadelz1/fake-charger/main/version.json",murl,512,g_ini);
    if(!murl[0]){ if(manual) MessageBoxW(hMain,L"Automatic updates are not set up yet.\nAsk the developer to enable them.",APP_TITLE,MB_ICONINFORMATION); return; }
    char buf[8192]; if(!http_get_text(murl,buf,sizeof buf)){ if(manual) MessageBoxW(hMain,L"Could not reach the update server.",APP_TITLE,MB_ICONWARNING); return; }
    wchar_t ver[64],url[512],sha[128]={0};
    if(!json_str(buf,"version",ver,64)||!json_str(buf,"url",url,512)){ if(manual) MessageBoxW(hMain,L"The update information was unreadable.",APP_TITLE,MB_ICONWARNING); return; }
    json_str(buf,"sha256",sha,128);
    if(parse_ver(ver)<=APP_VERNUM){ if(manual) MessageBoxW(hMain,L"You already have the latest version.",APP_TITLE,MB_ICONINFORMATION); return; }
    wchar_t msg[256]; wsprintfW(msg,L"A newer version (%s) is available.\nDownload and install it now?",ver);
    if(MessageBoxW(hMain,msg,APP_TITLE,MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH,tmp); lstrcatW(tmp,L"FakeChargerSetup-update.exe");
    if(!http_get_file(url,tmp)){ MessageBoxW(hMain,L"Download failed.",APP_TITLE,MB_ICONERROR); return; }
    if(sha[0]){ wchar_t got[80]; if(!sha256_file(tmp,got)||lstrcmpiW(got,sha)!=0){ DeleteFileW(tmp);
        MessageBoxW(hMain,L"The downloaded file failed its security check and was discarded.",APP_TITLE,MB_ICONERROR); return; } }
    ShellExecuteW(NULL,L"open",tmp,NULL,NULL,SW_SHOWNORMAL);   // installer handles stopping/replacing
    DestroyWindow(hMain);
}
static DWORD WINAPI update_thread(LPVOID p){ check_updates((BOOL)(UINT_PTR)p); return 0; }

// ---------- rendering ----------
static const int PAD=20, PW=384, PH=300, ROWH=30;
static void roundRect(GraphicsPath&p,Rect r,int d){ p.Reset(); if(d<1){p.AddRectangle(r);p.CloseFigure();return;}
    if(d>r.Width)d=r.Width; if(d>r.Height)d=r.Height;
    p.AddArc(r.X,r.Y,d,d,180,90); p.AddArc(r.X+r.Width-d,r.Y,d,d,270,90);
    p.AddArc(r.X+r.Width-d,r.Y+r.Height-d,d,d,0,90); p.AddArc(r.X,r.Y+r.Height-d,d,d,90,90); p.CloseFigure(); }
static void text(Graphics&g,const wchar_t*s,Font&f,Color c,int x,int y,int w,StringAlignment al,RectF*mo=NULL){
    SolidBrush b(c); StringFormat sf; sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentNear); sf.SetFormatFlags(StringFormatFlagsNoWrap);
    RectF box((REAL)x,(REAL)y,(REAL)w,120.0f); g.DrawString(s,-1,&f,box,&sf,&b);
    if(mo){ RectF bb; g.MeasureString(s,-1,&f,box,&sf,&bb); *mo=bb; } }
static void center(Graphics&g,const wchar_t*s,Font&f,Color c,Rect r){
    SolidBrush b(c); StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter);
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
        Font fTitle(t.fMain,(REAL)S(13),FontStyleBold,UnitPixel);
        Font fVer(t.fMain,(REAL)S(9),FontStyleRegular,UnitPixel);
        Font fBig(t.fBtn,(REAL)S(15),t.bold?FontStyleBold:FontStyleRegular,UnitPixel);
        Font fBody(t.fMain,(REAL)S(11),FontStyleRegular,UnitPixel);
        Font fSmall(t.fMain,(REAL)S(10),FontStyleRegular,UnitPixel);
        Font fBtn(t.fBtn,(REAL)S(10),t.bold?FontStyleBold:FontStyleRegular,UnitPixel);
        Font fLink(t.fMain,(REAL)S(10),FontStyleUnderline,UnitPixel);

        int y=S(PAD)+S(14);
        text(g,APP_TITLE,fTitle,t.titleCol,cx,y,cw-S(26),StringAlignmentNear);
        text(g,APP_VER,fVer,t.textMuted,cx,y+S(2),cw-S(26),StringAlignmentFar);
        int clo=S(PAD)+S(PW)-S(30); rcClose={clo,S(PAD)+S(8),clo+S(22),S(PAD)+S(28)};
        center(g,L"\x2715",fBody,t.closeCol,Rect(clo,S(PAD)+S(8),S(22),S(20)));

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
        center(g, on?L"\x26A1  Charger faked: ON":L"Charger faked: OFF", fBig, t.onText, pill);

        int sy=S(PAD)+S(110);
        if(on){ text(g,L"Every app now sees the charger connected.",fBody,t.textMain,cx,sy,cw,StringAlignmentNear);
            wchar_t b[96]; wsprintfW(b,L"Power reads handled: %ld",g_state->hits); text(g,b,fSmall,t.textMuted,cx,sy+S(20),cw,StringAlignmentNear); }
        else { text(g,L"Apps see the real power state.",fBody,t.textMain,cx,sy,cw,StringAlignmentNear);
            text(g,L"Tap the button above to turn it on.",fSmall,t.textMuted,cx,sy+S(20),cw,StringAlignmentNear); }
        SYSTEM_POWER_STATUS ps; GetSystemPowerStatus(&ps); wchar_t rb[120];
        wsprintfW(rb,L"Real power: %s, %d%%",ps.ACLineStatus==1?L"charger connected":L"on battery",ps.BatteryLifePercent==255?0:ps.BatteryLifePercent);
        text(g,rb,fSmall,t.textReal,cx,sy+S(42),cw,StringAlignmentNear);

        // buttons: row1 [Themes][Check for updates], row2 [Request feature or assistance]
        int r1=S(PAD)+S(176), bh=S(30), gap=S(10), bw=(cw-gap)/2;
        rcThemes={cx,r1,cx+bw,r1+bh}; rcUpdate={cx+bw+gap,r1,cx+cw,r1+bh};
        draw_button(g,t,Rect(cx,r1,bw,bh),L"Themes",fBtn);
        draw_button(g,t,Rect(cx+bw+gap,r1,bw,bh),L"Check for updates",fBtn);
        int r2=r1+bh+S(12); rcSupport={cx,r2,cx+cw,r2+bh};
        draw_button(g,t,Rect(cx,r2,cw,bh),L"Request feature or assistance",fBtn);

        RectF lm; int ly=r2+bh+S(12);
        text(g,CREDIT_TEXT,fLink,t.linkCol,cx,ly,cw,StringAlignmentNear,&lm);
        rcCredit={cx,ly-S(2),cx+(int)lm.Width+S(6),ly+(int)lm.Height+S(4)};
    }
    RECT wr; GetWindowRect(hMain,&wr); POINT src={0,0}; SIZE sz={W,H}; POINT dst={wr.left,wr.top};
    BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(hMain,screen,&dst,&sz,mem,&src,0,&bf,ULW_ALPHA);
    SelectObject(mem,oldb); DeleteObject(dib); DeleteDC(mem); ReleaseDC(NULL,screen);
}

static void place_window(int x,int y){ SetWindowPos(hMain,HWND_TOPMOST,x,y,S(PW+2*PAD),S(PH+2*PAD),SWP_NOACTIVATE); }
static void show_window(BOOL s){ ShowWindow(hMain,s?SW_SHOW:SW_HIDE); if(s){ SetForegroundWindow(hMain); render(); } }
static void do_toggle(void){ InterlockedExchange(&g_state->enabled,!g_state->enabled);
    WritePrivateProfileStringW(L"App",L"Enabled",g_state->enabled?L"1":L"0",g_ini); render(); tray_update(); }
static void do_quit(void){ InterlockedExchange(&g_state->enabled,0); DestroyWindow(hMain); }
static void set_theme(int i){ g_theme=(i%NTHEMES+NTHEMES)%NTHEMES; wchar_t n[8]; wsprintfW(n,L"%d",g_theme);
    WritePrivateProfileStringW(L"App",L"Theme",n,g_ini); render(); }

static void theme_menu(void){
    POINT pt; GetCursorPos(&pt); HMENU m=CreatePopupMenu();
    for(int i=0;i<NTHEMES;i++) AppendMenuW(m,MF_STRING|(i==g_theme?MF_CHECKED:0),IM_THEME0+i,THEMES[i].name);
    SetForegroundWindow(hMain);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_LEFTBUTTON,pt.x,pt.y,0,hMain,NULL); DestroyMenu(m);
    if(c>=IM_THEME0&&c<IM_THEME0+NTHEMES) set_theme(c-IM_THEME0);
}
static void tray_menu(void){
    POINT pt; GetCursorPos(&pt); HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING|(g_state->enabled?MF_CHECKED:0),IM_TOGGLE,L"Fake charger (ON/OFF)");
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING|(autostart_on()?MF_CHECKED:0),IM_AUTO,L"Start with Windows");
    AppendMenuW(m,MF_STRING,IM_SHOW,L"Show window");
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING,IM_QUIT,L"Quit (disable)");
    SetForegroundWindow(hMain);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hMain,NULL); DestroyMenu(m);
    switch(c){ case IM_TOGGLE: do_toggle(); break; case IM_AUTO: autostart_set(!autostart_on()); break;
        case IM_SHOW: show_window(TRUE); break; case IM_QUIT: do_quit(); break; }
}
static int hit(POINT p){ if(PtInRect(&rcClose,p))return 6; if(PtInRect(&rcToggle,p))return 1;
    if(PtInRect(&rcThemes,p))return 2; if(PtInRect(&rcUpdate,p))return 3; if(PtInRect(&rcSupport,p))return 4; if(PtInRect(&rcCredit,p))return 5; return 0; }

static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN:{ POINT p={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; g_press=hit(p);
        if(!g_press){ ReleaseCapture(); SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0);} return 0; }
    case WM_LBUTTONUP:{ POINT p={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; int hh=hit(p);
        if(g_press&&hh==g_press){ switch(g_press){
            case 1: do_toggle(); break;
            case 2: theme_menu(); break;
            case 3: CreateThread(NULL,0,update_thread,(LPVOID)(UINT_PTR)TRUE,0,NULL); break;
            case 4: ShellExecuteW(NULL,L"open",WA_URL,NULL,NULL,SW_SHOWNORMAL); break;
            case 5: ShellExecuteW(NULL,L"open",CREDIT_URL,NULL,NULL,SW_SHOWNORMAL); break;
            case 6: show_window(FALSE); break; } }
        g_press=0; return 0; }
    case WM_SETCURSOR:{ POINT p; GetCursorPos(&p); ScreenToClient(h,&p); SetCursor(LoadCursorW(NULL,hit(p)?IDC_HAND:IDC_ARROW)); return TRUE; }
    case WM_TRAY: if(LOWORD(l)==WM_LBUTTONUP||LOWORD(l)==WM_LBUTTONDBLCLK) show_window(TRUE); else if(LOWORD(l)==WM_RBUTTONUP) tray_menu(); return 0;
    case WM_TIMER: if(IsWindowVisible(h)) render(); else tray_update(); return 0;
    case WM_EXITSIZEMOVE:{ RECT wr; GetWindowRect(h,&wr); wchar_t n[16];
        wsprintfW(n,L"%ld",wr.left); WritePrivateProfileStringW(L"App",L"X",n,g_ini);
        wsprintfW(n,L"%ld",wr.top);  WritePrivateProfileStringW(L"App",L"Y",n,g_ini); return 0; }
    case WM_DESTROY: Shell_NotifyIconW(NIM_DELETE,&nid); if(g_remove)g_remove();
        if(g_quitEvt)SetEvent(g_quitEvt); if(g_helper)WaitForSingleObject(g_helper,3000); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}

int WINAPI wWinMain(HINSTANCE hi,HINSTANCE p,LPWSTR cmd,int show){
    (void)p; BOOL tray_start=(cmd&&wcsstr(cmd,L"/tray"));
    CreateMutexW(NULL,TRUE,FC_MUTEX_NAME);
    if(GetLastError()==ERROR_ALREADY_EXISTS){ HWND ex=FindWindowW(L"FakeChargerGlass",NULL); if(ex){ShowWindow(ex,SW_SHOW);SetForegroundWindow(ex);} return 0; }
    GetModuleFileNameW(NULL,g_dir,MAX_PATH); *wcsrchr(g_dir,L'\\')=0; wsprintfW(g_ini,L"%s\\FakeCharger.ini",g_dir);

    g_state=create_state(); if(!g_state){ MessageBoxW(NULL,L"Could not create shared state.",APP_TITLE,MB_ICONERROR); return 1; }
    g_state->enabled=1;                       // always start ON (global)
    g_theme=GetPrivateProfileIntW(L"App",L"Theme",0,g_ini); if(g_theme<0||g_theme>=NTHEMES)g_theme=0;

    wchar_t dll[MAX_PATH]; wsprintfW(dll,L"%s\\FakeChargerHook64.dll",g_dir); g_dll=LoadLibraryW(dll); BOOL ok64=FALSE;
    if(g_dll){ FcInstall_t inst=(FcInstall_t)GetProcAddress(g_dll,"FcInstallHook"); g_remove=(FcRemove_t)GetProcAddress(g_dll,"FcRemoveHook"); if(inst)ok64=inst(); }
    g_quitEvt=CreateEventW(NULL,TRUE,FALSE,FC_QUIT_EVENT);
    wchar_t hp[MAX_PATH]; wsprintfW(hp,L"%s\\FakeChargerHelper32.exe",g_dir);
    STARTUPINFOW si={sizeof si}; PROCESS_INFORMATION pi;
    if(CreateProcessW(hp,NULL,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi)){ g_helper=pi.hProcess; CloseHandle(pi.hThread); }
    if(!ok64) MessageBoxW(NULL,L"Could not install the hook. Try running as administrator.",APP_TITLE,MB_ICONWARNING);

    GdiplusStartupInput gi; GdiplusStartup(&g_gdip,&gi,NULL);
    icoOn=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(1),IMAGE_ICON,0,0,LR_DEFAULTSIZE);
    icoOff=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(2),IMAGE_ICON,0,0,LR_DEFAULTSIZE);
    WNDCLASSW wc={0}; wc.lpfnWndProc=WndProc; wc.hInstance=hi; wc.lpszClassName=L"FakeChargerGlass";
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

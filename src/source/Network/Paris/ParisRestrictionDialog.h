#pragma once
#include <algorithm>
#include <ctime>
#include <string>
#include <windows.h>

// This modal remains usable after the game stops rendering and its socket closes.
namespace {
struct ParisRestrictionCard {
    static constexpr int ArtWidth = 578, ArtHeight = 496;
    static constexpr RECT ButtonArt{156, 412, 422, 477};
    bool connectionIssue = false;
    std::wstring title, summary, scope, reason, expires;
    HWND window{}, reasonEdit{};
    HBITMAP art{};
    HFONT heading{}, body{}, detailFont{}, buttonFont{};
    HBRUSH editBackground{};
    int width{}, height{}, raisedCursor{};

    int X(int n) const { return MulDiv(n, width, ArtWidth); }
    int LayoutHeight() const { return connectionIssue ? 278 : ArtHeight; }
    int Y(int n) const { return MulDiv(n, height, LayoutHeight()); }
    RECT Box(int x, int y, int right, int bottom) const { return { X(x), Y(y), X(right), Y(bottom) }; }

    HFONT Font(int size, int weight) const {
        return CreateFontW(-Y(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Georgia");
    }
    void Blit(HDC dc, const RECT& dest, const RECT& src) const {
        HDC bitmapDC = CreateCompatibleDC(dc);
        auto previous = SelectObject(bitmapDC, art);
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, nullptr);
        StretchBlt(dc,dest.left,dest.top,dest.right-dest.left,dest.bottom-dest.top,bitmapDC,
            src.left,src.top,src.right-src.left,src.bottom-src.top,SRCCOPY);
        SelectObject(bitmapDC, previous);
        DeleteDC(bitmapDC);
    }
    void Text(HDC dc, const std::wstring& text, RECT r, HFONT font, COLORREF color, UINT flags) const {
        auto previous = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        DrawTextW(dc,text.c_str(),-1,&r,flags | DT_NOPREFIX);
        SelectObject(dc, previous);
    }
    void Position(HWND owner) {
        RECT area{};
        if (!GetWindowRect(owner,&area)) SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfoW(MonitorFromRect(&area,MONITOR_DEFAULTTONEAREST),&monitor);
        const auto& work=monitor.rcWork;
        HDC dc=GetDC(window);
        int desired=MulDiv(480,GetDeviceCaps(dc,LOGPIXELSX),96);
        ReleaseDC(window,dc);
        width=(std::min)(desired,static_cast<int>(work.right-work.left));
        width=(std::min)(width,MulDiv(work.bottom-work.top,ArtWidth,LayoutHeight()));
        height=MulDiv(width,LayoutHeight(),ArtWidth);
        int left=(std::max)(work.left,(std::min)(work.right-width,(area.left+area.right-width)/2));
        int top=(std::max)(work.top,(std::min)(work.bottom-height,(area.top+area.bottom-height)/2));
        SetWindowPos(window,HWND_TOP,left,top,width,height,0);
    }
    void MakeControls() {
        heading=Font(43,FW_BOLD); body=Font(23,FW_NORMAL); detailFont=Font(21,FW_NORMAL); buttonFont=Font(28,FW_BOLD);
        editBackground=CreateSolidBrush(RGB(26,25,23));
        if (connectionIssue) {
            auto addButton = [&](int id, const wchar_t* caption, int left, int right) {
                RECT b = Box(left,192,right,248);
                return CreateWindowExW(0,L"BUTTON",caption,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
                    b.left,b.top,b.right-b.left,b.bottom-b.top,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    GetModuleHandleW(nullptr),nullptr);
            };
            HWND retry=addButton(IDRETRY,L"Reintentar",104,278);
            addButton(IDCANCEL,L"Cerrar",300,474);
            SendMessageW(window,DM_SETDEFID,IDRETRY,0);
            SetFocus(retry);
            return;
        }
        auto r=Box(210,278,536,322);
        HDC dc=GetDC(window);
        auto former=SelectObject(dc,detailFont);
        RECT measured{0,0,r.right-r.left,0};
        DrawTextW(dc,reason.c_str(),-1,&measured,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX|DT_EDITCONTROL);
        SelectObject(dc,former);
        ReleaseDC(window,dc);
        if (measured.bottom > r.bottom-r.top || reason.find_first_of(L"\r\n") != std::wstring::npos) {
            reasonEdit=CreateWindowExW(0,L"EDIT",reason.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_VSCROLL|
                ES_READONLY|ES_MULTILINE|ES_AUTOVSCROLL,r.left,r.top,r.right-r.left,r.bottom-r.top,
                window,nullptr,GetModuleHandleW(nullptr),nullptr);
            SendMessageW(reasonEdit,WM_SETFONT,reinterpret_cast<WPARAM>(detailFont),TRUE);
        }
        const RECT b=Box(ButtonArt.left,ButtonArt.top,ButtonArt.right,ButtonArt.bottom);
        HWND ok=CreateWindowExW(0,L"BUTTON",L"Entendido",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
            b.left,b.top,b.right-b.left,b.bottom-b.top,window,reinterpret_cast<HMENU>(IDOK),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(window,DM_SETDEFID,IDOK,0);
        SetFocus(ok);
    }
    void Paint(HDC dc) const {
        if (connectionIssue) {
            // Use the unmarked leather and four corners of the Paris artwork.
            Blit(dc,Box(0,0,578,278),{27,63,110,103});
            Blit(dc,Box(0,0,578,12),{0,0,578,12});
            Blit(dc,Box(0,266,578,278),{0,484,578,496});
            Blit(dc,Box(0,12,12,266),{0,50,12,390});
            Blit(dc,Box(566,12,578,266),{566,50,578,390});
            Blit(dc,Box(0,0,42,42),{0,0,42,42});
            Blit(dc,Box(536,0,578,42),{536,0,578,42});
            Blit(dc,Box(0,236,42,278),{0,454,42,496});
            Blit(dc,Box(536,236,578,278),{536,454,578,496});
            constexpr UINT center=DT_CENTER|DT_VCENTER|DT_SINGLELINE;
            Text(dc,L"PARIS PROJECT",Box(20,23,558,51),detailFont,RGB(223,185,118),center);
            Text(dc,title,Box(15,59,563,113),heading,RGB(255,237,203),center);
            Text(dc,L"No se pudo consultar el acceso al juego.",Box(18,123,560,157),body,RGB(238,227,209),center);
            return;
        }
        Blit(dc,Box(0,0,ArtWidth,ArtHeight),{0,0,ArtWidth,ArtHeight});
        constexpr UINT center=DT_CENTER|DT_VCENTER|DT_SINGLELINE;
        constexpr UINT left=DT_LEFT|DT_VCENTER|DT_SINGLELINE;
        constexpr COLORREF ivory=RGB(250,236,208), gold=RGB(228,203,163);
        Text(dc,title,Box(12,101,566,162),heading,ivory,center);
        Text(dc,summary,Box(12,174,566,214),detailFont,ivory,center);
        Text(dc,L"Alcance",Box(59,224,190,273),body,gold,left);
        Text(dc,L"Motivo",Box(59,275,190,324),body,gold,left);
        Text(dc,L"Vence",Box(59,328,190,379),body,gold,left);
        Text(dc,scope,Box(214,224,537,273),body,ivory,left);
        if (!reasonEdit) {
            RECT r=Box(210,276,536,324), measured{0,0,r.right-r.left,0};
            auto old=SelectObject(dc,detailFont);
            DrawTextW(dc,reason.c_str(),-1,&measured,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX|DT_EDITCONTROL);
            SelectObject(dc,old);
            r.top+=(r.bottom-r.top-measured.bottom)/2;
            Text(dc,reason,r,detailFont,ivory,DT_WORDBREAK|DT_EDITCONTROL);
        }
        Text(dc,expires,Box(214,328,537,379),detailFont,ivory,left);
    }
    void PaintButton(const DRAWITEMSTRUCT& item) const {
        Blit(item.hDC,item.rcItem,ButtonArt);
        RECT label=item.rcItem;
        if (item.itemState & ODS_SELECTED) OffsetRect(&label,0,Y(2));
        wchar_t caption[32]{};
        GetWindowTextW(item.hwndItem,caption,32);
        Text(item.hDC,caption,label,connectionIssue ? detailFont : buttonFont,RGB(255,235,196),DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        if ((item.itemState & (ODS_FOCUS|ODS_NOFOCUSRECT))==ODS_FOCUS &&
            (SendMessageW(window,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)==0) {
            RECT focus=item.rcItem; InflateRect(&focus,-X(14),-Y(10)); DrawFocusRect(item.hDC,&focus);
        }
    }
    static INT_PTR CALLBACK Dialog(HWND dialog, UINT msg, WPARAM w, LPARAM l) {
        auto* card=reinterpret_cast<ParisRestrictionCard*>(GetWindowLongPtrW(dialog,DWLP_USER));
        if (msg==WM_INITDIALOG) {
            card=reinterpret_cast<ParisRestrictionCard*>(l);
            card->window=dialog;
            SetWindowLongPtrW(dialog,DWLP_USER,l);
            SetWindowTextW(dialog,card->title.c_str());
            ReleaseCapture(); ClipCursor(nullptr);
            do { ++card->raisedCursor; } while (ShowCursor(TRUE)<0);
            SetCursor(LoadCursorW(nullptr,IDC_ARROW));
            card->Position(GetParent(dialog)); card->MakeControls();
            return FALSE;
        }
        if (!card) return FALSE;
        switch (msg) {
        case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr,IDC_ARROW)); return TRUE;
        case WM_ERASEBKGND: return TRUE;
        case WM_PAINT: { PAINTSTRUCT ps{}; const auto dc=BeginPaint(dialog,&ps); card->Paint(dc); EndPaint(dialog,&ps); return TRUE; }
        case WM_DRAWITEM: card->PaintButton(*reinterpret_cast<DRAWITEMSTRUCT*>(l)); return TRUE;
        case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: {
            auto dc=reinterpret_cast<HDC>(w); SetTextColor(dc,RGB(250,236,208)); SetBkColor(dc,RGB(26,25,23));
            return reinterpret_cast<INT_PTR>(card->editBackground);
        }
        case WM_COMMAND:
            if (card->connectionIssue && LOWORD(w)==IDRETRY) { EndDialog(dialog,IDRETRY); return TRUE; }
            if (LOWORD(w)!=IDOK && LOWORD(w)!=IDCANCEL) return FALSE;
            [[fallthrough]];
        case WM_CLOSE: EndDialog(dialog,IDOK); return TRUE;
        }
        return FALSE;
    }
    ~ParisRestrictionCard() {
        for(int i=0;i<raisedCursor;++i) ShowCursor(FALSE);
        DeleteObject(art); DeleteObject(heading); DeleteObject(body); DeleteObject(detailFont); DeleteObject(buttonFont); DeleteObject(editBackground);
    }
};

std::wstring ParisLocalExpiry(unsigned long long stamp) {
    __time64_t end=static_cast<__time64_t>(stamp);
    struct tm local{};
    if (_localtime64_s(&local,&end)!=0) return L"Fecha no disponible";
    const auto wallTime=_mkgmtime64(&local);
    const int offset=static_cast<int>((wallTime-end)/60), magnitude=offset<0?-offset:offset;
    wchar_t text[72]{};
    swprintf_s(text,L"%02d/%02d/%04d %02d:%02d (UTC%c%02d:%02d)",local.tm_mday,local.tm_mon+1,local.tm_year+1900,
        local.tm_hour,local.tm_min,offset<0?L'-':L'+',magnitude/60,magnitude%60);
    return text;
}

INT_PTR RunParisCard(HWND owner,ParisRestrictionCard& card) {
    card.art=static_cast<HBITMAP>(LoadImageW(GetModuleHandleW(nullptr),L"PARIS_RESTRICTION",IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION));
    struct alignas(DWORD) EmptyDialog { DLGTEMPLATE header; WORD menu,cls,title; } spec{};
    spec.header.style=WS_POPUP|WS_CLIPCHILDREN;
    if (!card.art) return -1;
    return DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&spec.header,owner,ParisRestrictionCard::Dialog,reinterpret_cast<LPARAM>(&card));
}

bool RetryParisConnection() {
    ParisRestrictionCard card{};
    card.connectionIssue=true;
    card.title=L"Servidor sin respuesta";
    const auto result=RunParisCard(nullptr,card);
    if (result!=-1) return result==IDRETRY;
    return MessageBoxW(nullptr,L"No se pudo consultar el acceso al juego.",card.title.c_str(),MB_RETRYCANCEL)==IDRETRY;
}

void ShowParisRestriction(HWND owner,int scope,unsigned long long until,const std::wstring& reason,bool inWorld) {
    static const wchar_t* scopes[]={L"Cuenta",L"Personaje",L"Dirección IP",L"Equipo (HWID)",L"Sesión actual"};
    if (scope<0 || scope>4) return;
    ParisRestrictionCard card{};
    card.title=(inWorld || scope==4)?L"Sesión cerrada":L"Acceso suspendido";
    card.summary=scope==4?L"El servidor cerró tu sesión.":(until?L"El servidor aplicó un bloqueo temporal.":L"El servidor aplicó un bloqueo permanente.");
    card.scope=scopes[scope]; card.reason=reason;
    card.expires=scope==4?L"Podés volver a entrar.":(until?ParisLocalExpiry(until):L"Sin vencimiento");
    if (RunParisCard(owner,card)==-1)
        MessageBoxW(owner,(card.scope+L"\n\n"+reason+L"\n\n"+card.expires).c_str(),card.title.c_str(),MB_OK|MB_ICONINFORMATION);
}
}

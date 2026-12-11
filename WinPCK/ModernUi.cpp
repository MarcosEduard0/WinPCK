#include "tlib.h"
#include "resource.h"
#include "ModernUi.h"
#include <uxtheme.h>
#include <shellapi.h>
#include <string>
#include <initializer_list>
#include <gdiplus.h>
#include <dwmapi.h>
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")

namespace {
    const COLORREF& ink = UiTheme::Text;
    const COLORREF& muted = UiTheme::Muted;
    const COLORREF blue = RGB(0, 103, 220);
    const COLORREF& background = UiTheme::Panel;

    std::wstring ThemeSettingsPath() {
        wchar_t executable[32768] = {};
        const DWORD length = GetModuleFileNameW(nullptr, executable, 32768);
        if (!length || length >= 32768) return L"";
        const std::wstring path(executable, length);
        const size_t slash = path.find_last_of(L"\\/");
        return slash == std::wstring::npos ? L"" : path.substr(0, slash + 1) + L"WinPCK.ui.ini";
    }

    void MenuBackground(HMENU menu, HBRUSH brush) {
        if (!menu) return;
        MENUINFO info = { sizeof(info) };
        info.fMask = MIM_BACKGROUND;
        info.hbrBack = brush;
        SetMenuInfo(menu, &info);
        for (int i = 0; i < GetMenuItemCount(menu); ++i)
            MenuBackground(GetSubMenu(menu, i), brush);
    }

    void FillBackground(HDC dc, const RECT& rect) {
        HBRUSH brush = CreateSolidBrush(background);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }

    HFONT UiFont(int pixels, int weight) {
        return CreateFontW(-pixels, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }

    void Text(HDC dc, HFONT font, COLORREF color, const wchar_t* text,
        RECT rect, UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS) {
        HGDIOBJ old = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        DrawTextW(dc, text, -1, &rect, flags | DT_NOPREFIX);
        SelectObject(dc, old);
    }

    void Rounded(HDC dc, RECT rect, COLORREF fill, COLORREF border, int radius) {
        using namespace Gdiplus;
        Graphics graphics(dc);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        const REAL left = rect.left + 0.5f, top = rect.top + 0.5f;
        const REAL width = static_cast<REAL>(rect.right - rect.left - 1);
        const REAL height = static_cast<REAL>(rect.bottom - rect.top - 1);
        const REAL diameter = static_cast<REAL>(min(radius, min(width, height)));
        GraphicsPath path;
        path.AddArc(left, top, diameter, diameter, 180, 90);
        path.AddArc(left + width - diameter, top, diameter, diameter, 270, 90);
        path.AddArc(left + width - diameter, top + height - diameter, diameter, diameter, 0, 90);
        path.AddArc(left, top + height - diameter, diameter, diameter, 90, 90);
        path.CloseFigure();
        SolidBrush brush(Color(255, GetRValue(fill), GetGValue(fill), GetBValue(fill)));
        Pen pen(Color(255, GetRValue(border), GetGValue(border), GetBValue(border)), 1.0f);
        graphics.FillPath(&brush, &path);
        graphics.DrawPath(&pen, &path);
    }

    // Paths are rendered at the control's actual DPI; text remains native ClearType.
    void ActionIcon(HDC dc, UINT command, int x, int y, int size, bool enabled, bool onAccent = false) {
        using namespace Gdiplus;
        Graphics graphics(dc);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        graphics.TranslateTransform(static_cast<REAL>(x), static_cast<REAL>(y));
        graphics.ScaleTransform(size / 32.0f, size / 32.0f);
        auto color = [&](COLORREF value) {
            if (!enabled) value = UiTheme::Muted;
            if (onAccent) value = RGB(255, 255, 255);
            return Color(enabled ? 255 : 145, GetRValue(value), GetGValue(value), GetBValue(value));
        };
        Pen line(color(UiTheme::Accent), 1.8f), secondary(color(UiTheme::Muted), 1.6f);
        line.SetStartCap(LineCapRound); line.SetEndCap(LineCapRound); line.SetLineJoin(LineJoinRound);
        secondary.SetStartCap(LineCapRound); secondary.SetEndCap(LineCapRound);
        SolidBrush tint(color(UiTheme::Selection)), solid(color(UiTheme::Accent));
        auto page = [&](REAL left, REAL top, REAL width, REAL height) {
            PointF points[] = { {left, top}, {left + width - 6, top}, {left + width, top + 6},
                {left + width, top + height}, {left, top + height}, {left, top} };
            graphics.DrawLines(&line, points, 6);
            graphics.DrawLine(&line, left + width - 6, top, left + width - 6, top + 6);
            graphics.DrawLine(&line, left + width - 6, top + 6, left + width, top + 6);
        };
        auto package = [&] {
            PointF outline[] = { {5, 9}, {16, 4}, {27, 9}, {27, 24}, {16, 29}, {5, 24}, {5, 9} };
            graphics.DrawLines(&line, outline, 7);
            graphics.DrawLine(&line, 5, 9, 16, 14);
            graphics.DrawLine(&line, 16, 14, 27, 9);
            graphics.DrawLine(&line, 16, 14, 16, 29);
            graphics.DrawLine(&line, 10, 7, 22, 12);
            graphics.DrawLine(&line, 22, 12, 22, 17);
        };
        switch (command) {
        case ID_MENU_OPEN:
            page(5, 3, 20, 26);
            graphics.DrawLine(&line, 12, 5, 12, 11);
            graphics.DrawLine(&line, 10, 8, 14, 8);
            graphics.DrawLine(&line, 10, 12, 14, 12);
            graphics.DrawLine(&line, 12, 16, 29, 16);
            graphics.DrawLine(&line, 24, 11, 29, 16);
            graphics.DrawLine(&line, 24, 21, 29, 16);
            break;
        case ID_MENU_NEW: {
            PointF folder[] = { {2, 22}, {2, 7}, {10, 7}, {13, 10}, {24, 10}, {24, 14} };
            graphics.DrawLines(&secondary, folder, 6);
            graphics.DrawLine(&line, 4, 17, 13, 17);
            graphics.DrawLine(&line, 10, 14, 13, 17);
            graphics.DrawLine(&line, 10, 20, 13, 17);
            page(17, 16, 12, 14);
            graphics.DrawLine(&line, 22, 22, 22, 27);
            graphics.DrawLine(&line, 21, 24, 24, 24);
            break;
        }
        case ID_MENU_CLOSE:
            page(5, 3, 20, 26);
            graphics.DrawLine(&line, 11, 14, 20, 23);
            graphics.DrawLine(&line, 20, 14, 11, 23);
            break;
        case ID_MENU_UNPACK_SELECTED:
        case ID_MENU_UNPACK_ALL:
            graphics.DrawLine(&line, 5, 18, 5, 28);
            graphics.DrawLine(&line, 5, 28, 27, 28);
            graphics.DrawLine(&line, 27, 28, 27, 18);
            graphics.DrawLine(&line, 16, 4, 16, 21);
            graphics.DrawLine(&line, 10, 15, 16, 21);
            graphics.DrawLine(&line, 22, 15, 16, 21);
            if (command == ID_MENU_UNPACK_ALL) {
                graphics.DrawLine(&secondary, 6, 4, 6, 12);
                graphics.DrawLine(&secondary, 26, 4, 26, 12);
            }
            break;
        case ID_MENU_ADD:
            page(4, 3, 18, 26);
            graphics.DrawLine(&line, 24, 16, 24, 28);
            graphics.DrawLine(&line, 18, 22, 30, 22);
            break;
        case ID_MENU_REBUILD:
            graphics.DrawArc(&line, 5, 5, 22, 22, 205, 135);
            graphics.DrawLine(&line, 27, 4, 27, 12);
            graphics.DrawLine(&line, 27, 12, 19, 12);
            graphics.DrawArc(&line, 5, 5, 22, 22, 25, 135);
            graphics.DrawLine(&line, 5, 28, 5, 20);
            graphics.DrawLine(&line, 5, 20, 13, 20);
            break;
        case ID_MENU_SEARCH:
            graphics.DrawEllipse(&line, 4, 3, 18, 18);
            graphics.DrawLine(&line, 20, 20, 29, 29);
            break;
        case ID_MENU_COMPRESS_OPT:
            for (int i = 0; i < 3; ++i) {
                const int row = 7 + i * 9, knob = i == 1 ? 21 : 11;
                graphics.DrawLine(&secondary, 4, row, 28, row);
                graphics.FillEllipse(&tint, knob - 3, row - 3, 6, 6);
                graphics.DrawEllipse(&line, knob - 3, row - 3, 6, 6);
            }
            break;
        case ID_UI_DARK_MODE:
            if (UiTheme::Dark) {
                graphics.DrawEllipse(&line, 10, 10, 12, 12);
                const PointF starts[] = { {16, 2}, {26, 6}, {30, 16}, {26, 26}, {16, 30}, {6, 26}, {2, 16}, {6, 6} };
                const PointF ends[] = { {16, 5}, {24, 8}, {27, 16}, {24, 24}, {16, 27}, {8, 24}, {5, 16}, {8, 8} };
                for (int i = 0; i < 8; ++i) graphics.DrawLine(&line, starts[i], ends[i]);
            } else {
                GraphicsPath moon;
                moon.AddBezier(PointF(24, 4), PointF(9, -1), PointF(0, 13), PointF(8, 25));
                moon.AddBezier(PointF(8, 25), PointF(18, 34), PointF(31, 23), PointF(28, 17));
                moon.AddBezier(PointF(28, 17), PointF(18, 23), PointF(12, 12), PointF(24, 4));
                graphics.DrawPath(&line, &moon);
            }
            break;
        case ID_MENU_EXIT:
            graphics.DrawArc(&line, 5, 5, 22, 22, -48, 276);
            graphics.DrawLine(&line, 16, 2, 16, 16);
            break;
        case IDC_UI_EMPTY:
            package();
            break;
        default:
            graphics.DrawEllipse(&line, 4, 4, 24, 24);
            if (command == ID_MENU_ABOUT) {
                graphics.DrawArc(&line, 12, 9, 9, 9, 195, 240);
                graphics.DrawLine(&line, 16, 18, 16, 20);
            } else graphics.DrawLine(&line, 16, 14, 16, 23);
            graphics.FillEllipse(&solid, 15, command == ID_MENU_ABOUT ? 24 : 8, 2, 2);
            break;
        }
    }
}

ModernUi::~ModernUi() {
    if (font) DeleteObject(font);
    if (bold) DeleteObject(bold);
    if (heading) DeleteObject(heading);
    if (menuFont) DeleteObject(menuFont);
    if (contextMenu) DestroyMenu(contextMenu);
    if (treeImages) ImageList_Destroy(treeImages);
    if (backgroundBrush) DeleteObject(backgroundBrush);
    if (panelBrush) DeleteObject(panelBrush);
    if (surfaceBrush) DeleteObject(surfaceBrush);
    if (graphicsToken) Gdiplus::GdiplusShutdown(graphicsToken);
}

ModernUi::EmptyLayout ModernUi::GetEmptyLayout(int height) const {
    const bool compact = height < Scale(340);
    EmptyLayout layout = {};
    layout.imageWidth = layout.imageHeight = Scale(compact ? 44 : 64);
    layout.titleHeight = Scale(compact ? 34 : 40);
    layout.descriptionHeight = Scale(compact ? 24 : 28);
    layout.buttonHeight = Scale(42);
    layout.hintHeight = Scale(24);
    const int gap = Scale(compact ? 10 : 20), hintGap = Scale(compact ? 10 : 16);
    const int total = layout.imageHeight + gap + layout.titleHeight + layout.descriptionHeight + gap +
        layout.buttonHeight + hintGap + layout.hintHeight;
    layout.imageTop = max(Scale(12), (height - total) / 2);
    layout.titleTop = layout.imageTop + layout.imageHeight + gap;
    layout.descriptionTop = layout.titleTop + layout.titleHeight;
    layout.buttonTop = layout.descriptionTop + layout.descriptionHeight + gap;
    layout.hintTop = layout.buttonTop + layout.buttonHeight + hintGap;
    return layout;
}

void ModernUi::Initialize(HWND window) {
    parent = window;
    toolbar = GetDlgItem(parent, IDC_TOOLBAR);
    Gdiplus::GdiplusStartupInput graphicsInput;
    Gdiplus::GdiplusStartup(&graphicsToken, &graphicsInput, nullptr);
    HDC dc = GetDC(parent);
    dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(parent, dc);
    font = UiFont(Scale(15), FW_NORMAL);
    bold = UiFont(Scale(15), FW_SEMIBOLD);
    heading = UiFont(Scale(26), FW_SEMIBOLD);
    NONCLIENTMETRICSW metrics = { sizeof(metrics) };
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0))
        menuFont = CreateFontIndirectW(&metrics.lfMenuFont);
    backgroundBrush = CreateSolidBrush(UiTheme::Background);
    panelBrush = CreateSolidBrush(UiTheme::Panel);
    surfaceBrush = CreateSolidBrush(UiTheme::Surface);
    int cornerPreference = 2;
    DwmSetWindowAttribute(parent, 33, &cornerPreference, sizeof(cornerPreference));
    ThemeMenu(GetMenu(parent), true);
    contextMenu = LoadMenuW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDR_MENU_RCLICK));
    ThemeMenu(GetSubMenu(contextMenu, 0), false);

    auto label = [&](const wchar_t* text, int id) {
        return CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SS_CENTERIMAGE,
            0, 0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
    };
    brand = label(L"WinPCK", IDC_UI_BRAND);
    subtitle = label(L"Explorador de arquivos PCK", IDC_UI_SUBTITLE);
    fileTitle = label(L"Nenhum arquivo aberto", IDC_UI_FILETITLE);
    searchLabel = label(L"Busca rápida", IDC_UI_SEARCH_LABEL);
    search = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 1, 1,
        parent, reinterpret_cast<HMENU>(IDC_UI_SEARCH), GetModuleHandleW(nullptr), nullptr);
    SetWindowSubclass(search, SearchProc, 1, reinterpret_cast<DWORD_PTR>(this));
    SendMessageW(search, EM_SETLIMITTEXT, 255, 0);
    SendMessageW(search, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(10, 10));
    empty = label(L"", IDC_UI_EMPTY);
    SetWindowLongPtrW(empty, GWL_EXSTYLE, GetWindowLongPtrW(empty, GWL_EXSTYLE) | WS_EX_ACCEPTFILES);
    SetWindowSubclass(empty, EmptyProc, 1, reinterpret_cast<DWORD_PTR>(this));
    openButton = CreateWindowExW(0, L"BUTTON", L"Abrir PCK",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1,
        parent, reinterpret_cast<HMENU>(IDC_UI_OPEN), GetModuleHandleW(nullptr), nullptr);
    auto button = [&](const wchar_t* text, int id) {
        return CreateWindowExW(0, L"BUTTON", text,
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    };
    packButton = button(L"Compactar pasta", ID_MENU_NEW);
    backButton = button(L"←", ID_UI_BACK);
    forwardButton = button(L"→", ID_UI_FORWARD);
    upButton = button(L"↑", ID_UI_UP);
    sidebarButton = button(L"‹", ID_UI_TOGGLE_SIDEBAR);
    searchButton = button(L"", ID_UI_SEARCH_RUN);
    badge = label(L"Lido com sucesso", IDC_UI_BADGE);
    SetWindowLongPtrW(badge, GWL_STYLE, (GetWindowLongPtrW(badge, GWL_STYLE) & ~SS_TYPEMASK) | SS_OWNERDRAW);
    breadcrumb = label(L"Nenhum arquivo aberto", IDC_UI_BREADCRUMB);
    SetWindowLongPtrW(breadcrumb, GWL_STYLE, GetWindowLongPtrW(breadcrumb, GWL_STYLE) | SS_NOTIFY);
    SetWindowSubclass(breadcrumb, BreadcrumbProc, 1, reinterpret_cast<DWORD_PTR>(this));
    treeTitle = label(L"Árvore de Diretórios / Pastas", IDC_UI_TREE_TITLE);
    SetWindowLongPtrW(treeTitle, GWL_STYLE, (GetWindowLongPtrW(treeTitle, GWL_STYLE) & ~(SS_TYPEMASK | SS_CENTERIMAGE)) | SS_LEFT);
    treeEmpty = label(L"As pastas do pacote aparecerão aqui.", IDC_UI_TREE_EMPTY);
    SetWindowLongPtrW(treeEmpty, GWL_STYLE, (GetWindowLongPtrW(treeEmpty, GWL_STYLE) & ~(SS_TYPEMASK | SS_CENTERIMAGE)) | SS_CENTER);
    INITCOMMONCONTROLSEX controls = { sizeof(controls), ICC_TREEVIEW_CLASSES };
    InitCommonControlsEx(&controls);
    tree = CreateWindowExW(0, WC_TREEVIEWW, L"Pastas do pacote", WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        WS_CLIPSIBLINGS | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_DISABLEDRAGDROP,
        0, 0, 1, 1, parent, reinterpret_cast<HMENU>(IDC_UI_TREE), GetModuleHandleW(nullptr), nullptr);
    SetWindowTheme(tree, L"Explorer", nullptr);
    TreeView_SetBkColor(tree, UiTheme::Panel);
    TreeView_SetTextColor(tree, ink);
    TreeView_SetLineColor(tree, UiTheme::Border);
    TreeView_SetItemHeight(tree, Scale(28));
    treeImages = ImageList_Create(Scale(16), Scale(16), ILC_COLOR32 | ILC_MASK, 2, 0);
    for (int id : { IDI_ICON_APP, IDI_ICON_DIR }) {
        HICON icon = reinterpret_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(id),
            IMAGE_ICON, Scale(16), Scale(16), 0));
        ImageList_AddIcon(treeImages, icon);
        if (icon) DestroyIcon(icon);
    }
    TreeView_SetImageList(tree, treeImages, TVSIL_NORMAL);
    for (HWND control : { subtitle, fileTitle, search, searchLabel, tree, treeTitle, treeEmpty, badge, breadcrumb, GetDlgItem(parent, IDC_LIST),
        GetDlgItem(parent, IDC_STATUS), toolbar })
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    SendMessageW(brand, WM_SETFONT, reinterpret_cast<WPARAM>(heading), TRUE);
    SendMessageW(fileTitle, WM_SETFONT, reinterpret_cast<WPARAM>(bold), TRUE);
    HWND list = GetDlgItem(parent, IDC_LIST);
    SetWindowLongPtrW(list, GWL_STYLE, GetWindowLongPtrW(list, GWL_STYLE) | WS_CLIPSIBLINGS);
    SetWindowTheme(list, L"Explorer", nullptr);
    ListView_SetBkColor(list, UiTheme::Panel);
    ListView_SetTextColor(list, ink);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* columns[] = { L"Nome", L"Tipo", L"Tamanho atual", L"Tamanho compactado", L"Taxa", L"Caminho interno" };
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT;
        column.pszText = const_cast<wchar_t*>(columns[i]);
        ListView_SetColumn(list, i, &column);
    }
    SetWindowSubclass(ListView_GetHeader(list), HeaderProc, 1, reinterpret_cast<DWORD_PTR>(this));
    SetWindowTheme(GetDlgItem(parent, IDC_STATUS), L"", L"");
    SetWindowSubclass(GetDlgItem(parent, IDC_STATUS), StatusProc, 1, reinterpret_cast<DWORD_PTR>(this));
    SetWindowLongPtrW(GetDlgItem(parent, IDC_STATUS), GWL_STYLE, GetWindowLongPtrW(GetDlgItem(parent, IDC_STATUS), GWL_STYLE) | CCS_NORESIZE | CCS_NOPARENTALIGN);
    // Keep the original image indices: worker cancellation uses Stop at index 16.
    while (SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0) > 0)
        SendMessageW(toolbar, TB_DELETEBUTTON, 0, 0);
    struct Tool { UINT command; int image; };
    const Tool tools[] = {
        {ID_MENU_OPEN, 0}, {ID_MENU_NEW, 1}, {ID_MENU_CLOSE, 2}, {0, 0},
        {ID_MENU_UNPACK_SELECTED, 4}, {ID_MENU_UNPACK_ALL, 5}, {ID_MENU_ADD, 7}, {ID_MENU_REBUILD, 8}, {0, 0},
        {ID_MENU_INFO, 10}, {ID_MENU_SEARCH, 11}, {ID_MENU_COMPRESS_OPT, 12}, {0, 0},
        {ID_UI_DARK_MODE, 11}, {ID_MENU_ABOUT, 14}, {ID_MENU_EXIT, 15}
    };
    for (const auto& tool : tools) {
        TBBUTTON item = {};
        item.idCommand = tool.command;
        item.iBitmap = tool.command ? tool.image : Scale(12);
        item.fsStyle = tool.command ? BTNS_BUTTON : BTNS_SEP;
        item.fsState = TBSTATE_ENABLED;
        item.iString = -1;
        SendMessageW(toolbar, TB_ADDBUTTONS, 1, reinterpret_cast<LPARAM>(&item));
    }
    SetWindowTheme(toolbar, L"", L"");
    SetWindowLongPtrW(toolbar, GWL_STYLE, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS |
        CCS_NORESIZE | CCS_NOPARENTALIGN | CCS_NODIVIDER | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | TBSTYLE_WRAPABLE);
    SendMessageW(toolbar, TB_SETMAXTEXTROWS, 2, 0);
    SendMessageW(toolbar, TB_SETPADDING, 0, MAKELPARAM(Scale(10), Scale(8)));
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(Scale(96), Scale(104)));
    SetToolbarCaptions();
    initialized = true;
    const std::wstring settings = ThemeSettingsPath();
    ApplyTheme(!settings.empty() && GetPrivateProfileIntW(L"Interface", L"DarkMode", 0, settings.c_str()) != 0);
    SetNavigation(false, false, false);
    CheckMenuItem(GetMenu(parent), ID_UI_TOGGLE_SIDEBAR, MF_BYCOMMAND | MF_CHECKED);
    RECT rect;
    GetClientRect(parent, &rect);
    Layout(rect.right, rect.bottom);
    Update(false, false);
}

void ModernUi::SetToolbarCaptions() {
    struct Caption { UINT id; const wchar_t* text; int width; };
    const Caption captions[] = {
        {ID_MENU_OPEN, L"Abrir PCK", 96}, {ID_MENU_NEW, L"Compactar pasta", 120}, {ID_MENU_CLOSE, L"Fechar", 68},
        {ID_MENU_UNPACK_SELECTED, L"Extrair selecionado", 124}, {ID_MENU_UNPACK_ALL, L"Extrair tudo", 96},
        {ID_MENU_ADD, L"Adicionar arquivos", 120}, {ID_MENU_REBUILD, L"Organizar e reconstruir", 150},
        {ID_MENU_INFO, L"Informa\u00e7\u00f5es", 108}, {ID_MENU_SEARCH, L"Localizar", 88},
        {ID_MENU_COMPRESS_OPT, L"Op\u00e7\u00f5es de compress\u00e3o", 140},
        {ID_UI_DARK_MODE, UiTheme::Dark ? L"Tema claro" : L"Tema escuro", 96},
        {ID_MENU_ABOUT, L"Sobre", 64}, {ID_MENU_EXIT, L"Sair", 60}
    };
    for (const auto& caption : captions) {
        TBBUTTONINFOW info = { sizeof(info) };
        info.dwMask = TBIF_TEXT | TBIF_SIZE;
        info.cx = static_cast<WORD>(Scale(caption.width));
        info.pszText = const_cast<wchar_t*>(caption.text);
        SendMessageW(toolbar, TB_SETBUTTONINFOW, caption.id, reinterpret_cast<LPARAM>(&info));
    }
}

void ModernUi::Layout(int width, int height) {
    if (!initialized || width <= 0 || height <= 0) return;
    auto move = [](HWND child, int x, int y, int w, int h) {
        SetWindowPos(child, nullptr, x, y, max(1, w), max(1, h), SWP_NOZORDER | SWP_NOACTIVATE);
    };
    const int pad = Scale(16), top = Scale(62), statusHeight = Scale(32);
    move(brand, pad, Scale(8), Scale(126), Scale(36));
    move(subtitle, Scale(150), Scale(13), max(1, width - Scale(620)), Scale(28));
    move(searchLabel, width - Scale(438), Scale(14), Scale(90), Scale(28));
    move(search, width - Scale(318), Scale(19), Scale(254), Scale(22));
    move(searchButton, width - Scale(56), Scale(15), Scale(28), Scale(28));
    move(toolbar, pad, top, width - pad * 2, Scale(104));
    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    int toolbarHeight = Scale(104);
    const int count = static_cast<int>(SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0));
    for (int i = 0; i < count; ++i) {
        RECT button;
        if (SendMessageW(toolbar, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&button)))
            toolbarHeight = max(toolbarHeight, static_cast<int>(button.bottom));
    }
    move(toolbar, pad, top, width - pad * 2, toolbarHeight);
    const int titleY = top + toolbarHeight + Scale(18);
    HDC dc = GetDC(parent);
    HGDIOBJ old = SelectObject(dc, bold);
    SIZE titleExtent = {};
    const std::wstring title = archiveTitle.empty() ? L"Nenhum arquivo aberto" : L"Arquivo ativo: " + archiveTitle;
    GetTextExtentPoint32W(dc, title.c_str(), static_cast<int>(title.size()), &titleExtent);
    SelectObject(dc, old);
    ReleaseDC(parent, dc);
    const int titleWidth = min(width - Scale(250), max(Scale(220), static_cast<int>(titleExtent.cx) + Scale(16)));
    move(fileTitle, pad + Scale(8), titleY, titleWidth, Scale(32));
    move(badge, pad + Scale(20) + titleWidth, titleY + Scale(3), Scale(142), Scale(26));
    const int navigationY = titleY + Scale(38);
    const int navigationX = pad + (sidebarVisible ? 0 : Scale(38));
    move(backButton, navigationX, navigationY, Scale(32), Scale(32));
    move(forwardButton, navigationX + Scale(34), navigationY, Scale(32), Scale(32));
    move(upButton, navigationX + Scale(68), navigationY, Scale(32), Scale(32));
    move(breadcrumb, navigationX + Scale(108), navigationY, width - pad - navigationX - Scale(108), Scale(32));
    const int listY = navigationY + Scale(42);
    const int listHeight = max(Scale(40), height - listY - statusHeight - Scale(12));
    const int sidebarWidth = Scale(width < Scale(1100) ? 210 : 250);
    ShowWindow(tree, sidebarVisible ? SW_SHOW : SW_HIDE);
    ShowWindow(treeTitle, sidebarVisible ? SW_SHOW : SW_HIDE);
    move(treeTitle, pad + Scale(8), listY, sidebarWidth - Scale(42), Scale(48));
    move(tree, pad + 1, listY + Scale(50), sidebarWidth - 2, listHeight - Scale(51));
    move(sidebarButton, sidebarVisible ? pad + sidebarWidth - Scale(30) : pad,
        sidebarVisible ? listY : navigationY, Scale(28), Scale(30));
    move(treeEmpty, pad + Scale(16), listY + Scale(82), sidebarWidth - Scale(32), Scale(64));
    ShowWindow(treeEmpty, sidebarVisible && !archiveOpen ? SW_SHOW : SW_HIDE);
    const int listX = pad + (sidebarVisible ? sidebarWidth + Scale(10) : 0);
    const int listWidth = width - pad - listX;
    HWND list = GetDlgItem(parent, IDC_LIST);
    move(list, listX, listY, listWidth, listHeight);
    RECT listClient; GetClientRect(list, &listClient);
    const int available = listClient.right;
    const int widths[] = { max(Scale(180), available * 26 / 100), Scale(100), Scale(135),
        Scale(190), Scale(65), max(Scale(150), available - max(Scale(180), available * 26 / 100) - Scale(490)) };
    for (int i = 0; i < 6; ++i) ListView_SetColumnWidth(list, i, widths[i]);
    RECT header;
    GetWindowRect(ListView_GetHeader(list), &header);
    POINT headerBottom = { header.left, header.bottom };
    ScreenToClient(parent, &headerBottom);
    const int headerHeight = max(Scale(24), static_cast<int>(headerBottom.y) - listY);
    move(empty, listX + 1, listY + headerHeight, listWidth - 2, listHeight - headerHeight - 1);
    const EmptyLayout emptyLayout = GetEmptyLayout(listHeight - headerHeight - 1);
    const int actionsWidth = Scale(352), actionsX = listX + (listWidth - actionsWidth) / 2;
    move(openButton, actionsX, listY + headerHeight + emptyLayout.buttonTop, Scale(160), emptyLayout.buttonHeight);
    move(packButton, actionsX + Scale(172), listY + headerHeight + emptyLayout.buttonTop, Scale(180), emptyLayout.buttonHeight);
    HWND status = GetDlgItem(parent, IDC_STATUS);
    move(status, 0, height - statusHeight, width, statusHeight);
    const bool compact = width < Scale(1200);
    const int parts[] = { Scale(compact ? 125 : 160), Scale(compact ? 320 : 430),
        Scale(compact ? 420 : 560), Scale(compact ? 490 : 650), width - Scale(compact ? 155 : 180), -1 };
    SendMessageW(status, SB_SETPARTS, 6, reinterpret_cast<LPARAM>(parts));
    move(GetDlgItem(parent, IDC_PROGRESS), pad, height - statusHeight - Scale(5), width - pad * 2, Scale(4));
    if (!archiveOpen) RaiseEmptyState();
    InvalidateRect(parent, nullptr, TRUE);
    InvalidateRect(empty, nullptr, FALSE);
}

void ModernUi::RaiseEmptyState() {
    // Child windows are hit-tested in Z order. The list must stay behind this panel.
    const UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
    SetWindowPos(empty, HWND_TOP, 0, 0, 0, 0, flags);
    SetWindowPos(openButton, HWND_TOP, 0, 0, 0, 0, flags);
    SetWindowPos(packButton, HWND_TOP, 0, 0, 0, 0, flags);
    SetWindowPos(treeEmpty, HWND_TOP, 0, 0, 0, 0, flags);
}

void ModernUi::Update(bool isOpen, bool isWorking) {
    if (!initialized) return;
    if (stateKnown && archiveOpen == isOpen && working == isWorking) return;
    archiveOpen = isOpen;
    working = isWorking;
    stateKnown = true;
    ShowWindow(empty, isOpen ? SW_HIDE : SW_SHOW);
    ShowWindow(openButton, isOpen ? SW_HIDE : SW_SHOW);
    ShowWindow(packButton, isOpen ? SW_HIDE : SW_SHOW);
    ShowWindow(treeEmpty, sidebarVisible && !isOpen ? SW_SHOW : SW_HIDE);
    if (!isOpen) RaiseEmptyState();
    EnableWindow(openButton, !isWorking);
    EnableWindow(packButton, !isWorking);
    EnableWindow(search, !isWorking);
    EnableWindow(searchButton, !isWorking);
    EnableWindow(tree, isOpen && !isWorking);
    SetNavigation(canBack, canForward, canUp);
    ShowWindow(badge, isOpen ? SW_SHOW : SW_HIDE);
    InvalidateRect(badge, nullptr, FALSE);
    if (!isWorking) {
        SetToolbarCaptions();
        const UINT commands[] = { ID_MENU_CLOSE, ID_MENU_UNPACK_SELECTED, ID_MENU_UNPACK_ALL,
            ID_MENU_ADD, ID_MENU_REBUILD, ID_MENU_INFO, ID_MENU_SEARCH, ID_MENU_SIMPLIFY };
        for (UINT command : commands) {
            SendMessageW(toolbar, TB_ENABLEBUTTON, command, MAKELONG(isOpen, 0));
            EnableMenuItem(GetMenu(parent), command, MF_BYCOMMAND | (isOpen ? MF_ENABLED : MF_GRAYED));
        }
    }
    if (!isOpen) {
        SetWindowTextW(fileTitle, L"Nenhum arquivo aberto");
        archiveTitle.clear();
        SetLocation(L"");
        SetFormat(L"");
        SetWindowTextW(search, L"");
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(L"Nenhum arquivo aberto"));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(L""));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 2, reinterpret_cast<LPARAM>(L""));
        if (!isWorking) {
            SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 3, reinterpret_cast<LPARAM>(L""));
            SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 4, reinterpret_cast<LPARAM>(L"Pronto"));
        }
    }
    ShowWindow(GetDlgItem(parent, IDC_PROGRESS), isWorking ? SW_SHOW : SW_HIDE);
    InvalidateRect(GetDlgItem(parent, IDC_STATUS), nullptr, FALSE);
    InvalidateRect(toolbar, nullptr, FALSE);
}

void ModernUi::SetArchiveTitle(const wchar_t* title) {
    if (fileTitle) {
        archiveTitle = title;
        std::wstring text = L"Arquivo ativo: ";
        text += title;
        SetWindowTextW(fileTitle, text.c_str());
        SetWindowTextW(search, L"");
        RECT client; GetClientRect(parent, &client); Layout(client.right, client.bottom);
    }
}

LRESULT ModernUi::DrawToolbar(NMCUSTOMDRAW* draw) {
    if (draw->dwDrawStage == CDDS_PREPAINT) {
        RECT client;
        GetClientRect(toolbar, &client);
        FillBackground(draw->hdc, client);
        // Paint the whole native toolbar to avoid its legacy etched row dividers.
        // Hit testing, tooltips, keyboard navigation and commands remain native.
        const int count = static_cast<int>(SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0));
        const int hot = static_cast<int>(SendMessageW(toolbar, TB_GETHOTITEM, 0, 0));
        HPEN pen = CreatePen(PS_SOLID, 1, UiTheme::Border);
        HGDIOBJ previous = SelectObject(draw->hdc, pen);
        for (int i = 0; i < count; ++i) {
            TBBUTTON button = {}; RECT rect = {};
            SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button));
            SendMessageW(toolbar, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rect));
            if (button.fsStyle & BTNS_SEP) {
                if (rect.right - rect.left <= Scale(20)) {
                    const int x = (rect.left + rect.right) / 2;
                    MoveToEx(draw->hdc, x, rect.top + Scale(16), nullptr);
                    LineTo(draw->hdc, x, rect.bottom - Scale(16));
                }
                continue;
            }
            NMCUSTOMDRAW item = *draw;
            item.dwDrawStage = CDDS_ITEMPREPAINT;
            item.dwItemSpec = button.idCommand;
            item.rc = rect;
            item.uItemState = i == hot ? CDIS_HOT : 0;
            if (button.fsState & TBSTATE_PRESSED) item.uItemState |= CDIS_SELECTED;
            if (i == hot && GetFocus() == toolbar) item.uItemState |= CDIS_FOCUS;
            DrawToolbar(&item);
        }
        SelectObject(draw->hdc, previous); DeleteObject(pen);
        return CDRF_SKIPDEFAULT;
    }
    if (draw->dwDrawStage != CDDS_ITEMPREPAINT) return CDRF_DODEFAULT;
    if (!draw->dwItemSpec) return CDRF_DODEFAULT;
    TBBUTTONINFOW button = { sizeof(button) };
    wchar_t caption[128] = {};
    button.dwMask = TBIF_IMAGE | TBIF_TEXT | TBIF_STATE;
    button.pszText = caption;
    button.cchText = 128;
    SendMessageW(toolbar, TB_GETBUTTONINFOW, draw->dwItemSpec, reinterpret_cast<LPARAM>(&button));
    const bool enabled = (button.fsState & TBSTATE_ENABLED) != 0;
    const bool primary = draw->dwItemSpec == ID_MENU_OPEN;
    const bool hot = (draw->uItemState & (CDIS_HOT | CDIS_SELECTED)) != 0;
    RECT rect = draw->rc;
    InflateRect(&rect, -Scale(3), -Scale(4));
    FillBackground(draw->hdc, draw->rc);
    if (primary || hot) {
        Rounded(draw->hdc, rect, primary ? blue : UiTheme::Surface,
            primary ? blue : UiTheme::Border, Scale(10));
    }
    // The existing index 16 is the Stop action while a worker is running.
    if (button.iImage == 16 || !graphicsToken) {
        HIMAGELIST images = reinterpret_cast<HIMAGELIST>(SendMessageW(toolbar, TB_GETIMAGELIST, 0, 0));
        ImageList_Draw(images, button.iImage, draw->hdc, (rect.left + rect.right - 32) / 2,
            rect.top + Scale(8), ILD_TRANSPARENT);
    } else if (graphicsToken) {
        ActionIcon(draw->hdc, static_cast<UINT>(draw->dwItemSpec),
            (rect.left + rect.right - Scale(32)) / 2, rect.top + Scale(8), Scale(32), enabled, primary);
    }
    RECT textRect = { rect.left + Scale(4), rect.top + Scale(44), rect.right - Scale(4), rect.bottom - Scale(2) };
    Text(draw->hdc, bold, !enabled ? RGB(109, 119, 134) : (primary ? RGB(255, 255, 255) : ink),
        caption, textRect, DT_CENTER | DT_WORDBREAK);
    if (draw->uItemState & CDIS_FOCUS) DrawFocusRect(draw->hdc, &rect);
    return CDRF_SKIPDEFAULT;
}

bool ModernUi::DrawButton(const DRAWITEMSTRUCT* item) {
    if (item->CtlID == IDC_UI_BADGE) {
        RECT rect = item->rcItem;
        FillRect(item->hDC, &rect, panelBrush);
        Rounded(item->hDC, rect, UiTheme::Dark ? RGB(37, 57, 48) : RGB(231, 245, 235),
            UiTheme::Dark ? RGB(66, 100, 80) : RGB(172, 209, 182), Scale(16));
        Text(item->hDC, font, UiTheme::Success, working ? L"Em operação" : L"Lido com sucesso",
            rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return true;
    }
    if (item->CtlID == ID_UI_BACK || item->CtlID == ID_UI_FORWARD || item->CtlID == ID_UI_UP ||
        item->CtlID == ID_UI_TOGGLE_SIDEBAR || item->CtlID == ID_UI_SEARCH_RUN) {
        RECT rect = item->rcItem;
        FillRect(item->hDC, &rect, item->CtlID == ID_UI_SEARCH_RUN ? surfaceBrush : panelBrush);
        if (item->itemState & ODS_SELECTED) Rounded(item->hDC, rect, UiTheme::Surface, UiTheme::Border, Scale(6));
        if (item->CtlID == ID_UI_SEARCH_RUN) {
            Gdiplus::Graphics graphics(item->hDC);
            graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen pen(Gdiplus::Color(255, 170, 183, 200), 1.5f);
            graphics.DrawEllipse(&pen, Scale(8), Scale(7), Scale(12), Scale(12));
            graphics.DrawLine(&pen, Scale(19), Scale(18), Scale(25), Scale(24));
        } else {
            wchar_t label[8] = {};
            GetWindowTextW(item->hwndItem, label, 8);
            Text(item->hDC, heading, item->itemState & ODS_DISABLED ? RGB(93, 103, 117) : ink,
                label, rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        if (item->itemState & ODS_FOCUS) { InflateRect(&rect, -3, -3); DrawFocusRect(item->hDC, &rect); }
        return true;
    }
    if (item->CtlID != IDC_UI_OPEN && item->CtlID != ID_MENU_NEW) return false;
    RECT rect = item->rcItem;
    FillRect(item->hDC, &rect, panelBrush);
    const COLORREF color = item->itemState & ODS_DISABLED ? RGB(109, 119, 134) :
        (item->itemState & ODS_SELECTED ? RGB(0, 77, 175) : blue);
    const bool primary = item->CtlID == IDC_UI_OPEN;
    Rounded(item->hDC, rect, primary ? color : UiTheme::Surface, primary ? color : UiTheme::Border, Scale(12));
    Text(item->hDC, bold, item->itemState & ODS_DISABLED ? muted : (primary ? RGB(255, 255, 255) : ink),
        primary ? L"Abrir PCK" : L"Compactar pasta", rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (item->itemState & ODS_FOCUS) { InflateRect(&rect, -4, -4); DrawFocusRect(item->hDC, &rect); }
    return true;
}

LRESULT CALLBACK ModernUi::EmptyProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto ui = reinterpret_cast<ModernUi*>(data);
    if (message == WM_PAINT) { ui->PaintEmpty(window); return 0; }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_DROPFILES) { SendMessageW(ui->parent, message, wp, lp); return 0; }
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, EmptyProc, id);
    return DefSubclassProc(window, message, wp, lp);
}

LRESULT CALLBACK ModernUi::SearchProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto ui = reinterpret_cast<ModernUi*>(data);
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, SearchProc, id);
    const LRESULT result = DefSubclassProc(window, message, wp, lp);
    if (message == WM_PAINT && GetWindowTextLengthW(window) == 0 && GetFocus() != window) {
        HDC dc = GetDC(window);
        RECT rect; GetClientRect(window, &rect);
        rect.left += 10; rect.right -= 10;
        Text(dc, ui->font, muted, L"Buscar arquivos... (Ctrl+F)", rect);
        ReleaseDC(window, dc);
    }
    return result;
}

void ModernUi::PaintEmpty(HWND window) {
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT rect;
    GetClientRect(window, &rect);
    FillRect(dc, &rect, panelBrush);
    const EmptyLayout layout = GetEmptyLayout(rect.bottom);
    ActionIcon(dc, IDC_UI_EMPTY, (rect.right - layout.imageWidth) / 2, layout.imageTop, layout.imageWidth, true);
    RECT title = { Scale(12), layout.titleTop, rect.right - Scale(12), layout.titleTop + layout.titleHeight };
    Text(dc, heading, ink, L"Nenhum arquivo aberto", title, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    RECT description = { Scale(20), layout.descriptionTop, rect.right - Scale(20), layout.descriptionTop + layout.descriptionHeight };
    Text(dc, font, muted, L"Abra um .pck ou compacte uma pasta para começar.", description, DT_CENTER | DT_WORDBREAK);
    RECT hint = { Scale(12), layout.hintTop, rect.right - Scale(12), layout.hintTop + layout.hintHeight };
    Text(dc, font, muted, L"ou arraste e solte um arquivo PCK, ZUP ou CUP aqui", hint, DT_CENTER | DT_SINGLELINE);
    EndPaint(window, &paint);
}

void ModernUi::ThemeMenu(HMENU menu, bool topLevel) {
    if (!menu) return;
    MENUINFO info = { sizeof(info) };
    info.fMask = MIM_BACKGROUND;
    info.hbrBack = panelBrush;
    SetMenuInfo(menu, &info);
    for (int i = 0; i < GetMenuItemCount(menu); ++i) {
        wchar_t text[256] = {};
        MENUITEMINFOW item = { sizeof(item) };
        item.fMask = MIIM_STRING | MIIM_FTYPE | MIIM_SUBMENU;
        item.dwTypeData = text;
        item.cch = 255;
        GetMenuItemInfoW(menu, i, TRUE, &item);
        if (item.fType & MFT_SEPARATOR) continue;
        auto label = std::make_unique<MenuLabel>();
        label->text = text;
        label->topLevel = topLevel;
        label->submenu = item.hSubMenu != nullptr;
        MENUITEMINFOW themed = { sizeof(themed) };
        themed.fMask = MIIM_FTYPE | MIIM_DATA;
        themed.fType = item.fType | MFT_OWNERDRAW;
        themed.dwItemData = reinterpret_cast<ULONG_PTR>(label.get());
        SetMenuItemInfoW(menu, i, TRUE, &themed);
        menuLabels.push_back(std::move(label));
        if (item.hSubMenu) ThemeMenu(item.hSubMenu, false);
    }
    DrawMenuBar(parent);
}

bool ModernUi::MeasureMenu(MEASUREITEMSTRUCT* item) {
    if (item->CtlType != ODT_MENU || !item->itemData) return false;
    const auto label = reinterpret_cast<const MenuLabel*>(item->itemData);
    HDC dc = GetDC(parent);
    HGDIOBJ old = SelectObject(dc, label->topLevel && menuFont ? menuFont : font);
    SIZE extent;
    GetTextExtentPoint32W(dc, label->text.c_str(), static_cast<int>(label->text.size()), &extent);
    SelectObject(dc, old);
    ReleaseDC(parent, dc);
    item->itemHeight = Scale(label->topLevel ? 24 : 30);
    item->itemWidth = extent.cx + Scale(label->topLevel ? 36 : 64);
    return true;
}

bool ModernUi::DrawMenu(const DRAWITEMSTRUCT* item) {
    if (item->CtlType != ODT_MENU || !item->itemData) return false;
    const auto label = reinterpret_cast<const MenuLabel*>(item->itemData);
    const bool active = item->itemState & (ODS_SELECTED | ODS_HOTLIGHT);
    HBRUSH brush = CreateSolidBrush(active ? UiTheme::Surface : UiTheme::Panel);
    FillRect(item->hDC, &item->rcItem, brush);
    DeleteObject(brush);
    RECT text = item->rcItem;
    text.left += Scale(label->topLevel ? 6 : 28);
    text.right -= Scale(label->topLevel ? 2 : 24);
    const size_t tab = label->text.find(L'\t');
    const COLORREF color = item->itemState & ODS_DISABLED ? muted : ink;
    Text(item->hDC, label->topLevel && menuFont ? menuFont : font, color, label->text.substr(0, tab).c_str(), text);
    if (tab != std::wstring::npos)
        Text(item->hDC, font, muted, label->text.substr(tab + 1).c_str(), text, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
    if (item->itemState & ODS_CHECKED) {
        RECT check = item->rcItem;
        check.right = check.left + Scale(24);
        Text(item->hDC, font, UiTheme::Accent, L"✓", check, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (label->submenu && !label->topLevel) {
        RECT arrow = item->rcItem;
        arrow.left = arrow.right - Scale(22);
        Text(item->hDC, font, color, L"›", arrow, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    return true;
}

void ModernUi::ApplyTheme(bool dark) {
    UiTheme::SetDark(dark);
    HBRUSH oldBackground = backgroundBrush, oldPanel = panelBrush, oldSurface = surfaceBrush;
    backgroundBrush = CreateSolidBrush(UiTheme::Background);
    panelBrush = CreateSolidBrush(UiTheme::Panel);
    surfaceBrush = CreateSolidBrush(UiTheme::Surface);
    MenuBackground(GetMenu(parent), panelBrush);
    MenuBackground(contextMenu, panelBrush);
    DeleteObject(oldBackground);
    DeleteObject(oldPanel);
    DeleteObject(oldSurface);

    // Preserve the native caption controls and the current archive/navigation.
    BOOL darkCaption = dark;
    DwmSetWindowAttribute(parent, 20, &darkCaption, sizeof(darkCaption));
    COLORREF captionColor = UiTheme::Background, captionText = UiTheme::Text;
    DwmSetWindowAttribute(parent, 35, &captionColor, sizeof(captionColor));
    DwmSetWindowAttribute(parent, 36, &captionText, sizeof(captionText));
    HWND list = GetDlgItem(parent, IDC_LIST);
    for (HWND control : { tree, list }) {
        const HRESULT themed = SetWindowTheme(control, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        if (FAILED(themed)) SetWindowTheme(control, L"Explorer", nullptr);
    }
    TreeView_SetBkColor(tree, UiTheme::Panel);
    TreeView_SetTextColor(tree, UiTheme::Text);
    TreeView_SetLineColor(tree, UiTheme::Border);
    ListView_SetBkColor(list, UiTheme::Panel);
    ListView_SetTextBkColor(list, UiTheme::Panel);
    ListView_SetTextColor(list, UiTheme::Text);
    SetToolbarCaptions();
    SendMessageW(toolbar, TB_ENABLEBUTTON, ID_UI_DARK_MODE, MAKELONG(TRUE, 0));
    CheckMenuItem(GetMenu(parent), ID_UI_DARK_MODE, MF_BYCOMMAND | (dark ? MF_CHECKED : MF_UNCHECKED));
    DrawMenuBar(parent);
    RedrawWindow(parent, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

bool ModernUi::ToggleDarkMode() {
    ApplyTheme(!UiTheme::Dark);
    const std::wstring settings = ThemeSettingsPath();
    return !settings.empty() && WritePrivateProfileStringW(L"Interface", L"DarkMode",
        UiTheme::Dark ? L"1" : L"0", settings.c_str()) != FALSE;
}

HMENU ModernUi::ContextMenu() const { return contextMenu ? GetSubMenu(contextMenu, 0) : nullptr; }

bool ModernUi::ColorControl(UINT message, HDC dc, HWND control, HBRUSH* brush) {
    if (!backgroundBrush) return false;
    if (message != WM_CTLCOLORDLG && message != WM_CTLCOLORSTATIC &&
        message != WM_CTLCOLOREDIT && message != WM_CTLCOLORBTN) return false;
    const bool input = control == search;
    const bool panel = control == fileTitle || control == treeTitle || control == treeEmpty;
    SetBkColor(dc, input ? UiTheme::Surface : (panel ? UiTheme::Panel : UiTheme::Background));
    SetTextColor(dc, control == subtitle || control == searchLabel || control == treeEmpty ? muted : ink);
    *brush = input ? surfaceBrush : (panel ? panelBrush : backgroundBrush);
    return true;
}

void ModernUi::PaintHost() {
    if (!parent || !backgroundBrush) return;
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(parent, &paint);
    RECT client;
    GetClientRect(parent, &client);
    FillRect(dc, &client, backgroundBrush);
    auto childRect = [&](HWND child) {
        RECT rect;
        GetWindowRect(child, &rect);
        MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&rect), 2);
        return rect;
    };
    if (initialized) {
        RECT toolbarRect = childRect(toolbar);
        InflateRect(&toolbarRect, Scale(4), Scale(5));
        Rounded(dc, toolbarRect, UiTheme::Panel, UiTheme::Panel, Scale(12));
        RECT navigation = childRect(fileTitle), bottom = childRect(breadcrumb);
        navigation.left = Scale(12);
        navigation.right = client.right - Scale(12);
        navigation.top -= Scale(4);
        navigation.bottom = bottom.bottom + Scale(6);
        Rounded(dc, navigation, UiTheme::Panel, UiTheme::Panel, Scale(10));
        RECT searchRect = childRect(search), searchIcon = childRect(searchButton);
        searchRect.left -= Scale(14);
        searchRect.top = searchIcon.top - Scale(5);
        searchRect.right = searchIcon.right + Scale(8);
        searchRect.bottom = searchIcon.bottom + Scale(5);
        Rounded(dc, searchRect, UiTheme::Surface, UiTheme::Border, Scale(24));
        if (sidebarVisible) {
            RECT side = childRect(tree), sideTitle = childRect(treeTitle);
            side.top = sideTitle.top;
            InflateRect(&side, 1, 1);
            Rounded(dc, side, UiTheme::Panel, UiTheme::Border, Scale(6));
        }
    }
    EndPaint(parent, &paint);
}

void ModernUi::SetLocation(const std::wstring& relativePath) {
    relativeLocation = relativePath;
    crumbs.clear();
    if (!archiveTitle.empty()) crumbs.push_back({ archiveTitle, L"", {} });
    std::wstring normalized = relativePath;
    for (wchar_t& ch : normalized) if (ch == L'/') ch = L'\\';
    std::wstring current;
    size_t start = 0;
    while (start < normalized.size()) {
        const size_t end = normalized.find(L'\\', start);
        const std::wstring segment = normalized.substr(start, end == std::wstring::npos ? end : end - start);
        if (!segment.empty()) {
            current += segment;
            current += L'\\';
            crumbs.push_back({ segment, current, {} });
        }
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    std::wstring accessible = archiveTitle.empty() ? L"Nenhum arquivo aberto" : archiveTitle + L" > " + relativePath;
    if (breadcrumb) {
        SetWindowTextW(breadcrumb, accessible.c_str());
        InvalidateRect(breadcrumb, nullptr, FALSE);
    }
}

void ModernUi::PaintBreadcrumb(HWND window, HDC dc) {
    RECT client;
    GetClientRect(window, &client);
    Rounded(dc, client, UiTheme::Surface, UiTheme::Border, Scale(6));
    if (crumbs.empty()) {
        RECT text = client; text.left += Scale(12);
        Text(dc, font, muted, L"Nenhum arquivo aberto", text);
        return;
    }
    HICON folder = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_ICON_DIR));
    DrawIconEx(dc, Scale(10), (client.bottom - Scale(16)) / 2, folder, Scale(16), Scale(16), 0, nullptr, DI_NORMAL);
    HGDIOBJ old = SelectObject(dc, font);
    int x = Scale(36);
    for (auto& crumb : crumbs) {
        SIZE extent;
        GetTextExtentPoint32W(dc, crumb.text.c_str(), static_cast<int>(crumb.text.size()), &extent);
        crumb.bounds = { x, 0, min(client.right - Scale(8), x + extent.cx + Scale(10)), client.bottom };
        if (crumb.bounds.right <= x) { crumb.bounds = {}; continue; }
        Text(dc, font, ink, crumb.text.c_str(), crumb.bounds);
        x = crumb.bounds.right;
        if (&crumb != &crumbs.back() && x < client.right - Scale(20)) {
            RECT arrow = { x, 0, x + Scale(22), client.bottom };
            Text(dc, font, muted, L"›", arrow, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            x += Scale(22);
        }
    }
    SelectObject(dc, old);
}

LRESULT CALLBACK ModernUi::BreadcrumbProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto ui = reinterpret_cast<ModernUi*>(data);
    if (message == WM_NCHITTEST) return HTCLIENT;
    if (message == WM_PAINT) {
        PAINTSTRUCT paint; HDC dc = BeginPaint(window, &paint); ui->PaintBreadcrumb(window, dc); EndPaint(window, &paint); return 0;
    }
    if (message == WM_PRINTCLIENT) { ui->PaintBreadcrumb(window, reinterpret_cast<HDC>(wp)); return 0; }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_LBUTTONUP && ui->archiveOpen && !ui->working) {
        UpdateWindow(window);
        const POINT point = { static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)) };
        for (const auto& crumb : ui->crumbs) if (PtInRect(&crumb.bounds, point)) {
            ui->breadcrumbTarget = crumb.path;
            PostMessageW(ui->parent, WM_COMMAND, ID_UI_BREADCRUMB, 0);
            break;
        }
        return 0;
    }
    if (message == WM_SETCURSOR) { SetCursor(LoadCursor(nullptr, IDC_HAND)); return TRUE; }
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, BreadcrumbProc, id);
    return DefSubclassProc(window, message, wp, lp);
}

void ModernUi::SetNavigation(bool back, bool forward, bool up) {
    canBack = back; canForward = forward; canUp = up;
    EnableWindow(backButton, back && !working);
    EnableWindow(forwardButton, forward && !working);
    EnableWindow(upButton, up && !working);
}

void ModernUi::ToggleSidebar() {
    sidebarVisible = !sidebarVisible;
    SetWindowTextW(sidebarButton, sidebarVisible ? L"‹" : L"☰");
    CheckMenuItem(GetMenu(parent), ID_UI_TOGGLE_SIDEBAR, MF_BYCOMMAND | (sidebarVisible ? MF_CHECKED : MF_UNCHECKED));
    RECT rect; GetClientRect(parent, &rect); Layout(rect.right, rect.bottom);
}

void ModernUi::SetFormat(const wchar_t* format) {
    const std::wstring text = format && *format ? std::wstring(L"Formato: ") + format : L"Sem pacote";
    SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 5, reinterpret_cast<LPARAM>(text.c_str()));
}

LRESULT ModernUi::DrawTree(NMTVCUSTOMDRAW* draw) {
    if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
    if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
        draw->clrText = ink;
        draw->clrTextBk = draw->nmcd.uItemState & CDIS_SELECTED ? UiTheme::Selection : UiTheme::Panel;
    }
    return CDRF_DODEFAULT;
}

void ModernUi::PaintHeader(HWND window, HDC dc) {
    RECT client; GetClientRect(window, &client);
    FillRect(dc, &client, surfaceBrush);
    HPEN pen = CreatePen(PS_SOLID, 1, UiTheme::Border);
    HGDIOBJ old = SelectObject(dc, pen);
    for (int i = 0; i < Header_GetItemCount(window); ++i) {
        RECT rect; Header_GetItemRect(window, i, &rect);
        wchar_t label[128] = {};
        HDITEMW item = {}; item.mask = HDI_TEXT | HDI_FORMAT; item.pszText = label; item.cchTextMax = 128;
        Header_GetItem(window, i, &item);
        MoveToEx(dc, rect.right - 1, rect.top, nullptr); LineTo(dc, rect.right - 1, rect.bottom);
        RECT text = rect; text.left += Scale(10); text.right -= Scale(12);
        Text(dc, font, ink, label, text, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | (item.fmt & HDF_RIGHT ? DT_RIGHT : DT_LEFT));
        if (item.fmt & (HDF_SORTUP | HDF_SORTDOWN)) {
            RECT arrow = rect; arrow.left = arrow.right - Scale(14);
            Text(dc, font, muted, item.fmt & HDF_SORTUP ? L"⌃" : L"⌄", arrow, DT_VCENTER | DT_SINGLELINE | DT_CENTER);
        }
    }
    SelectObject(dc, old); DeleteObject(pen);
}

LRESULT CALLBACK ModernUi::HeaderProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto ui = reinterpret_cast<ModernUi*>(data);
    if (message == WM_PAINT) { PAINTSTRUCT paint; HDC dc = BeginPaint(window, &paint); ui->PaintHeader(window, dc); EndPaint(window, &paint); return 0; }
    if (message == WM_PRINTCLIENT) { ui->PaintHeader(window, reinterpret_cast<HDC>(wp)); return 0; }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, HeaderProc, id);
    return DefSubclassProc(window, message, wp, lp);
}

void ModernUi::PaintStatus(HWND window, HDC dc) {
    RECT client; GetClientRect(window, &client);
    FillRect(dc, &client, backgroundBrush);
    int parts[6] = {};
    const int count = min(6, static_cast<int>(SendMessageW(window, SB_GETPARTS, 6, reinterpret_cast<LPARAM>(parts))));
    int left = 0;
    HPEN pen = CreatePen(PS_SOLID, 1, UiTheme::Border);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, 0, 0, nullptr); LineTo(dc, client.right, 0);
    if (!archiveOpen) {
        RECT label = { Scale(16), 0, client.right - Scale(16), client.bottom };
        Text(dc, font, ink, working ? L"Nenhum arquivo aberto | Em operação" : L"Nenhum arquivo aberto | Pronto", label);
        const int length = LOWORD(SendMessageW(window, SB_GETTEXTLENGTHW, 4, 0));
        std::wstring feedback(min(length, 4096) + 1, L'\0');
        if (length <= 4096) SendMessageW(window, SB_GETTEXTW, 4, reinterpret_cast<LPARAM>(feedback.data()));
        if (feedback[0] && wcscmp(feedback.c_str(), L"Pronto") != 0) {
            label.left = Scale(330);
            Text(dc, font, muted, feedback.c_str(), label, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        SelectObject(dc, old); DeleteObject(pen);
        return;
    }
    for (int i = 0; i < count; ++i) {
        const int length = LOWORD(SendMessageW(window, SB_GETTEXTLENGTHW, i, 0));
        std::wstring text(min(length, 4096) + 1, L'\0');
        if (length <= 4096) SendMessageW(window, SB_GETTEXTW, i, reinterpret_cast<LPARAM>(&text[0]));
        text.resize(min(length, 4096));
        if (i == 3 && text.empty() && !working) text = L"Pronto";
        if (i == 4 && text == L"Pronto") text.clear();
        const int right = parts[i] < 0 ? client.right : parts[i];
        RECT rect = { left + Scale(8), Scale(1), right - Scale(8), client.bottom };
        Text(dc, font, i == 5 ? muted : ink, text.c_str(), rect);
        if (i) { MoveToEx(dc, left, Scale(7), nullptr); LineTo(dc, left, client.bottom - Scale(7)); }
        left = right;
    }
    SelectObject(dc, old); DeleteObject(pen);
}

LRESULT CALLBACK ModernUi::StatusProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto ui = reinterpret_cast<ModernUi*>(data);
    if (message == WM_PAINT) { PAINTSTRUCT paint; HDC dc = BeginPaint(window, &paint); ui->PaintStatus(window, dc); EndPaint(window, &paint); return 0; }
    if (message == WM_PRINTCLIENT) { ui->PaintStatus(window, reinterpret_cast<HDC>(wp)); return 0; }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, StatusProc, id);
    return DefSubclassProc(window, message, wp, lp);
}

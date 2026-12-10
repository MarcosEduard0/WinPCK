#include "tlib.h"
#include "resource.h"
#include "ModernUi.h"
#include <uxtheme.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <initializer_list>
#include <gdiplus.h>
#include <dwmapi.h>
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shlwapi.lib")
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
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, 1, border);
        HGDIOBJ oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
        RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
        SelectObject(dc, oldPen);
        SelectObject(dc, oldBrush);
        DeleteObject(pen);
        DeleteObject(brush);
    }

    // Colored, scalable icons with one palette and transparent backgrounds.
    void ActionIcon(HDC dc, UINT command, int x, int y, int size, bool enabled) {
        using namespace Gdiplus;
        Graphics graphics(dc);
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        graphics.TranslateTransform(static_cast<REAL>(x), static_cast<REAL>(y));
        graphics.ScaleTransform(size / 32.0f, size / 32.0f);
        auto color = [enabled](BYTE r, BYTE g, BYTE b) {
            return enabled ? Color(255, r, g, b) : Color(255, 170, 182, 198);
        };
        LinearGradientBrush azure(Point(0, 2), Point(0, 30), color(88, 190, 255), color(0, 92, 212));
        LinearGradientBrush gold(Point(0, 9), Point(0, 29), color(255, 229, 140), color(246, 173, 38));
        LinearGradientBrush green(Point(0, 2), Point(0, 30), color(139, 226, 91), color(31, 150, 40));
        LinearGradientBrush red(Point(0, 3), Point(0, 29), color(255, 145, 114), color(225, 47, 40));
        LinearGradientBrush paper(Point(4, 2), Point(28, 30), Color(255, 255, 255, 255), color(220, 235, 249));
        SolidBrush white(Color(255, 255, 255, 255)), fold(color(180, 215, 245));
        SolidBrush orange(color(221, 145, 37)), shadow(Color(enabled ? 24 : 10, 35, 58, 83));
        Pen blueEdge(color(35, 125, 209), 1.2f), goldEdge(color(220, 153, 38), 1.0f);
        Pen greenEdge(color(53, 142, 38), 1.0f), redEdge(color(203, 60, 48), 1.0f);
        Pen whiteLine(Color(255, 255, 255, 255), 2.4f);
        whiteLine.SetStartCap(LineCapRound);
        whiteLine.SetEndCap(LineCapRound);
        auto polygon = [&](const PointF* points, int count, Brush* fill, Pen* edge = nullptr) {
            graphics.FillPolygon(fill, points, count);
            if (edge) graphics.DrawPolygon(edge, points, count);
        };
        auto rounded = [&](REAL px, REAL py, REAL w, REAL h, REAL radius, Brush* fill, Pen* edge) {
            GraphicsPath path;
            path.AddArc(px, py, radius * 2, radius * 2, 180, 90);
            path.AddArc(px + w - radius * 2, py, radius * 2, radius * 2, 270, 90);
            path.AddArc(px + w - radius * 2, py + h - radius * 2, radius * 2, radius * 2, 0, 90);
            path.AddArc(px, py + h - radius * 2, radius * 2, radius * 2, 90, 90);
            path.CloseFigure();
            graphics.FillPath(fill, &path);
            if (edge) graphics.DrawPath(edge, &path);
        };
        graphics.FillEllipse(&shadow, 3, 27, 27, 4);
        switch (command) {
        case ID_MENU_OPEN: {
            rounded(3, 6, 13, 8, 2, &gold, &goldEdge);
            rounded(3, 10, 26, 18, 2, &orange, &goldEdge);
            PointF front[] = { PointF(5, 13), PointF(30, 13), PointF(27, 28), PointF(2, 28) };
            polygon(front, 4, &gold, &goldEdge);
            Pen shine(Color(175, 255, 255, 255), 1.0f);
            graphics.DrawLine(&shine, 6, 15, 27, 15);
            break;
        }
        case ID_MENU_NEW: {
            PointF page[] = { PointF(6, 2), PointF(19, 2), PointF(26, 9), PointF(26, 28), PointF(6, 28) };
            polygon(page, 5, &paper, &blueEdge);
            PointF corner[] = { PointF(19, 2), PointF(19, 9), PointF(26, 9) };
            polygon(corner, 3, &fold, &blueEdge);
            graphics.FillEllipse(&green, 17, 17, 14, 14);
            graphics.DrawEllipse(&greenEdge, 17, 17, 14, 14);
            graphics.DrawLine(&whiteLine, 24, 20, 24, 28);
            graphics.DrawLine(&whiteLine, 20, 24, 28, 24);
            break;
        }
        case ID_MENU_CLOSE: {
            PointF cross[] = { PointF(7, 3), PointF(16, 12), PointF(25, 3), PointF(29, 7),
                PointF(20, 16), PointF(29, 25), PointF(25, 29), PointF(16, 20),
                PointF(7, 29), PointF(3, 25), PointF(12, 16), PointF(3, 7) };
            polygon(cross, 12, &red, &redEdge);
            break;
        }
        case ID_MENU_EXIT: {
            Pen ring(color(220, 62, 49), 3.2f);
            ring.SetStartCap(LineCapRound);
            ring.SetEndCap(LineCapRound);
            graphics.DrawArc(&ring, 4, 5, 24, 24, -48, 276);
            graphics.DrawLine(&ring, 16, 2, 16, 17);
            break;
        }
        case ID_MENU_UNPACK_SELECTED:
        case ID_MENU_UNPACK_ALL: {
            PointF left[] = { PointF(4, 16), PointF(16, 20), PointF(16, 30), PointF(4, 26) };
            PointF right[] = { PointF(16, 20), PointF(28, 16), PointF(28, 26), PointF(16, 30) };
            polygon(left, 4, &gold, &goldEdge);
            polygon(right, 4, &orange, &goldEdge);
            PointF lid[] = { PointF(4, 16), PointF(16, 12), PointF(28, 16), PointF(16, 20) };
            polygon(lid, 4, &gold, &goldEdge);
            PointF arrow[] = { PointF(11, 8), PointF(17, 2), PointF(23, 8), PointF(20, 8),
                PointF(20, 18), PointF(14, 18), PointF(14, 8) };
            polygon(arrow, 7, &green, &greenEdge);
            if (command == ID_MENU_UNPACK_ALL) {
                PointF second[] = { PointF(1, 7), PointF(6, 2), PointF(11, 7), PointF(8, 7),
                    PointF(8, 15), PointF(4, 15), PointF(4, 7) };
                polygon(second, 7, &green, &greenEdge);
            }
            break;
        }
        case ID_MENU_ADD: {
            PointF plus[] = { PointF(13, 2), PointF(19, 2), PointF(19, 13), PointF(30, 13),
                PointF(30, 19), PointF(19, 19), PointF(19, 30), PointF(13, 30),
                PointF(13, 19), PointF(2, 19), PointF(2, 13), PointF(13, 13) };
            polygon(plus, 12, &green, &greenEdge);
            break;
        }
        case ID_MENU_REBUILD: {
            Pen first(color(32, 143, 226), 4.2f), second(color(81, 179, 45), 4.2f);
            first.SetStartCap(LineCapRound);
            second.SetStartCap(LineCapRound);
            graphics.DrawArc(&first, 4, 4, 24, 24, 185, 135);
            graphics.DrawArc(&second, 4, 4, 24, 24, 5, 135);
            PointF upper[] = { PointF(25, 1), PointF(30, 12), PointF(19, 10) };
            PointF lower[] = { PointF(7, 31), PointF(2, 20), PointF(13, 22) };
            polygon(upper, 3, &azure);
            polygon(lower, 3, &green);
            break;
        }
        case ID_UI_DARK_MODE: {
            if (UiTheme::Dark) {
                Pen rays(color(235, 162, 29), 2.2f);
                rays.SetStartCap(LineCapRound);
                rays.SetEndCap(LineCapRound);
                const PointF starts[] = { {16, 2}, {26, 6}, {30, 16}, {26, 26},
                    {16, 30}, {6, 26}, {2, 16}, {6, 6} };
                const PointF ends[] = { {16, 5}, {24, 8}, {27, 16}, {24, 24},
                    {16, 27}, {8, 24}, {5, 16}, {8, 8} };
                for (int i = 0; i < 8; ++i) graphics.DrawLine(&rays, starts[i], ends[i]);
                graphics.FillEllipse(&gold, 8, 8, 16, 16);
                graphics.DrawEllipse(&goldEdge, 8, 8, 16, 16);
            } else {
                GraphicsPath moon;
                moon.AddBezier(PointF(24, 4), PointF(9, -1), PointF(0, 13), PointF(8, 25));
                moon.AddBezier(PointF(8, 25), PointF(18, 34), PointF(31, 23), PointF(28, 17));
                moon.AddBezier(PointF(28, 17), PointF(18, 23), PointF(12, 12), PointF(24, 4));
                moon.CloseFigure();
                graphics.FillPath(&azure, &moon);
                graphics.DrawPath(&blueEdge, &moon);
                graphics.FillEllipse(&gold, 26, 3, 4, 4);
                graphics.FillEllipse(&gold, 20, 10, 3, 3);
            }
            break;
        }
        case ID_MENU_COMPRESS_OPT: {
            LinearGradientBrush metal(Point(2, 2), Point(28, 29), color(153, 174, 193), color(61, 81, 101));
            Pen edge(color(49, 72, 94), 1.0f);
            PointF wrench[] = { PointF(28, 2), PointF(23, 7), PointF(26, 10), PointF(31, 5),
                PointF(30, 13), PointF(24, 16), PointF(20, 14), PointF(9, 29),
                PointF(4, 30), PointF(2, 26), PointF(17, 11), PointF(16, 6), PointF(20, 2) };
            polygon(wrench, 12, &metal, &edge);
            graphics.FillEllipse(&white, 4, 25, 3, 3);
            break;
        }
        default:
            graphics.FillEllipse(&azure, 2, 2, 28, 28);
            graphics.DrawEllipse(&blueEdge, 2, 2, 28, 28);
            graphics.DrawLine(&whiteLine, 16, 14, 16, 24);
            graphics.FillEllipse(&white, 14, 7, 4, 4);
            break;
        }
    }
}

ModernUi::~ModernUi() {
    if (font) DeleteObject(font);
    if (bold) DeleteObject(bold);
    if (heading) DeleteObject(heading);
    if (menuFont) DeleteObject(menuFont);
    delete illustration;
    if (contextMenu) DestroyMenu(contextMenu);
    if (treeImages) ImageList_Destroy(treeImages);
    if (backgroundBrush) DeleteObject(backgroundBrush);
    if (panelBrush) DeleteObject(panelBrush);
    if (surfaceBrush) DeleteObject(surfaceBrush);
    if (graphicsToken) Gdiplus::GdiplusShutdown(graphicsToken);
}

void ModernUi::LoadIllustration() {
    if (!graphicsToken) return;
    HMODULE module = GetModuleHandleW(nullptr);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(IDR_PCK_ILLUSTRATION), RT_RCDATA);
    if (!resource) return;
    HGLOBAL loaded = LoadResource(module, resource);
    const auto bytes = static_cast<const BYTE*>(LockResource(loaded));
    IStream* stream = SHCreateMemStream(bytes, SizeofResource(module, resource));
    if (!stream) return;
    {
        Gdiplus::Bitmap original(stream);
        if (original.GetLastStatus() == Gdiplus::Ok) {
            // Clone the decoded pixels so the image does not retain the resource stream.
            illustration = original.Clone(0, 0, original.GetWidth(), original.GetHeight(), PixelFormat32bppPARGB);
            if (illustration && illustration->GetLastStatus() != Gdiplus::Ok) {
                delete illustration;
                illustration = nullptr;
            }
        }
    }
    stream->Release();
    if (!illustration) return;
    const int width = static_cast<int>(illustration->GetWidth());
    const int height = static_cast<int>(illustration->GetHeight());
    illustrationBounds = { 0, 0, width, height };
    Gdiplus::BitmapData data = {};
    Gdiplus::Rect area(0, 0, width, height);
    if (illustration->LockBits(&area, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data) != Gdiplus::Ok)
        return;
    RECT visible = { width, height, 0, 0 };
    for (int y = 0; y < height; ++y) {
        const BYTE* row = static_cast<const BYTE*>(data.Scan0) + y * data.Stride;
        for (int x = 0; x < width; ++x) {
            if (!row[x * 4 + 3]) continue;
            visible.left = min(visible.left, x);
            visible.top = min(visible.top, y);
            visible.right = max(visible.right, x + 1);
            visible.bottom = max(visible.bottom, y + 1);
        }
    }
    illustration->UnlockBits(&data);
    // Ignore transparent margins when sizing the package, without modifying the PNG.
    if (visible.right > visible.left && visible.bottom > visible.top) illustrationBounds = visible;
}

ModernUi::EmptyLayout ModernUi::GetEmptyLayout(int height) const {
    const bool compact = height < Scale(390);
    EmptyLayout layout = {};
    layout.titleHeight = Scale(compact ? 36 : 40);
    layout.descriptionHeight = Scale(compact ? 22 : 30);
    layout.buttonHeight = Scale(compact ? 40 : 46);
    layout.hintHeight = Scale(compact ? 22 : 24);
    const int imageGap = Scale(compact ? 8 : 16);
    const int titleGap = Scale(compact ? 0 : 4);
    const int buttonGap = Scale(compact ? 10 : 16);
    const int hintGap = Scale(compact ? 6 : 12);
    const int fixedHeight = layout.titleHeight + layout.descriptionHeight + layout.buttonHeight +
        layout.hintHeight + imageGap + titleGap + buttonGap + hintGap;
    const double aspect = static_cast<double>(illustrationBounds.right - illustrationBounds.left) /
        (illustrationBounds.bottom - illustrationBounds.top);
    const int availableHeight = max(Scale(32), height - Scale(16) - fixedHeight);
    layout.imageWidth = min(Scale(compact ? 160 : 200), static_cast<int>(availableHeight * aspect));
    layout.imageHeight = max(1, static_cast<int>(layout.imageWidth / aspect));
    layout.imageTop = max(Scale(8), (height - fixedHeight - layout.imageHeight) / 2);
    layout.titleTop = layout.imageTop + layout.imageHeight + imageGap;
    layout.descriptionTop = layout.titleTop + layout.titleHeight + titleGap;
    layout.buttonTop = layout.descriptionTop + layout.descriptionHeight + buttonGap;
    layout.hintTop = layout.buttonTop + layout.buttonHeight + hintGap;
    return layout;
}

void ModernUi::Initialize(HWND window) {
    parent = window;
    toolbar = GetDlgItem(parent, IDC_TOOLBAR);
    Gdiplus::GdiplusStartupInput graphicsInput;
    Gdiplus::GdiplusStartup(&graphicsToken, &graphicsInput, nullptr);
    LoadIllustration();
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
    fileTitle = label(L"Arquivo ativo: (nenhum)", IDC_UI_FILETITLE);
    searchLabel = label(L"Busca rápida:", IDC_UI_SEARCH_LABEL);
    search = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 1, 1,
        parent, reinterpret_cast<HMENU>(IDC_UI_SEARCH), GetModuleHandleW(nullptr), nullptr);
    SendMessageW(search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Buscar arquivos... (Ctrl+F)"));
    SendMessageW(search, EM_SETLIMITTEXT, 255, 0);
    SendMessageW(search, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(10, 10));
    empty = label(L"", IDC_UI_EMPTY);
    SetWindowLongPtrW(empty, GWL_EXSTYLE, GetWindowLongPtrW(empty, GWL_EXSTYLE) | WS_EX_ACCEPTFILES);
    SetWindowSubclass(empty, EmptyProc, 1, reinterpret_cast<DWORD_PTR>(this));
    openButton = CreateWindowExW(0, L"BUTTON", L"Abrir arquivo...",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1,
        parent, reinterpret_cast<HMENU>(IDC_UI_OPEN), GetModuleHandleW(nullptr), nullptr);
    auto button = [&](const wchar_t* text, int id) {
        return CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    };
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
    for (HWND control : { subtitle, fileTitle, search, searchLabel, tree, treeTitle, badge, breadcrumb, GetDlgItem(parent, IDC_LIST),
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
    for (int i = static_cast<int>(SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0)) - 1; i >= 0; --i) {
        TBBUTTON button = {}; SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button));
        if (button.fsStyle & BTNS_SEP) SendMessageW(toolbar, TB_DELETEBUTTON, i, 0);
    }
    SetWindowTheme(toolbar, L"", L"");
    SetWindowLongPtrW(toolbar, GWL_STYLE, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS |
        CCS_NORESIZE | CCS_NOPARENTALIGN | CCS_NODIVIDER | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | TBSTYLE_WRAPABLE);
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(Scale(98), Scale(100)));
    SendMessageW(toolbar, TB_SETMAXTEXTROWS, 2, 0);
    SendMessageW(toolbar, TB_SETPADDING, 0, MAKELPARAM(Scale(14), Scale(12)));

    // Text and padding changes recalculate the native button height.
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(Scale(98), Scale(100)));
    const LRESULT searchIndex = SendMessageW(toolbar, TB_COMMANDTOINDEX, ID_MENU_SEARCH, 0);
    if (searchIndex >= 0) SendMessageW(toolbar, TB_SETCMDID, searchIndex, ID_UI_DARK_MODE);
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
        {ID_MENU_OPEN, L"Abrir arquivo", 108}, {ID_MENU_NEW, L"Novo", 78}, {ID_MENU_CLOSE, L"Fechar", 78},
        {ID_MENU_UNPACK_SELECTED, L"Extrair selecionado", 124}, {ID_MENU_UNPACK_ALL, L"Extrair tudo", 110},
        {ID_MENU_ADD, L"Adicionar arquivos", 112}, {ID_MENU_REBUILD, L"Organizar e reconstruir", 136},
        {ID_MENU_INFO, L"Informa\u00e7\u00f5es", 110},
        {ID_UI_DARK_MODE, UiTheme::Dark ? L"Tema claro" : L"Tema escuro", 92},
        {ID_MENU_COMPRESS_OPT, L"Op\u00e7\u00f5es de compress\u00e3o", 132}, {ID_MENU_ABOUT, L"Sobre", 78},
        {ID_MENU_EXIT, L"Sair", 72}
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
    move(searchLabel, width - Scale(438), Scale(14), Scale(100), Scale(28));
    move(search, width - Scale(326), Scale(18), Scale(266), Scale(24));
    move(searchButton, width - Scale(54), Scale(12), Scale(34), Scale(34));
    move(toolbar, pad, top, width - pad * 2, Scale(100));
    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    int toolbarHeight = Scale(100);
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
    const std::wstring title = L"Arquivo ativo: " + (archiveTitle.empty() ? L"(nenhum)" : archiveTitle);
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
    const int sidebarWidth = Scale(width < Scale(1100) ? 200 : 240);
    ShowWindow(tree, sidebarVisible ? SW_SHOW : SW_HIDE);
    ShowWindow(treeTitle, sidebarVisible ? SW_SHOW : SW_HIDE);
    move(treeTitle, pad + Scale(8), listY, sidebarWidth - Scale(42), Scale(30));
    move(tree, pad + 1, listY + Scale(32), sidebarWidth - 2, listHeight - Scale(33));
    move(sidebarButton, sidebarVisible ? pad + sidebarWidth - Scale(30) : pad,
        sidebarVisible ? listY : navigationY, Scale(28), Scale(30));
    const int listX = pad + (sidebarVisible ? sidebarWidth + Scale(10) : 0);
    const int listWidth = width - pad - listX;
    HWND list = GetDlgItem(parent, IDC_LIST);
    move(list, listX, listY, listWidth, listHeight);
    RECT listClient; GetClientRect(list, &listClient);
    const int widths[] = { max(Scale(240), static_cast<int>(listClient.right) - Scale(710)), Scale(140), Scale(145),
        Scale(180), Scale(75), Scale(170) };
    for (int i = 0; i < 6; ++i) ListView_SetColumnWidth(list, i, widths[i]);
    RECT header;
    GetWindowRect(ListView_GetHeader(list), &header);
    POINT headerBottom = { header.left, header.bottom };
    ScreenToClient(parent, &headerBottom);
    const int headerHeight = max(Scale(24), static_cast<int>(headerBottom.y) - listY);
    move(empty, listX + 1, listY + headerHeight, listWidth - 2, listHeight - headerHeight - 1);
    const EmptyLayout emptyLayout = GetEmptyLayout(listHeight - headerHeight - 1);
    move(openButton, listX + (listWidth - Scale(264)) / 2, listY + headerHeight + emptyLayout.buttonTop,
        Scale(264), emptyLayout.buttonHeight);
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
}

void ModernUi::Update(bool isOpen, bool isWorking) {
    if (!initialized) return;
    if (stateKnown && archiveOpen == isOpen && working == isWorking) return;
    archiveOpen = isOpen;
    working = isWorking;
    stateKnown = true;
    ShowWindow(empty, isOpen ? SW_HIDE : SW_SHOW);
    ShowWindow(openButton, isOpen ? SW_HIDE : SW_SHOW);
    if (!isOpen) RaiseEmptyState();
    EnableWindow(openButton, !isWorking);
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
        SetWindowTextW(fileTitle, L"Arquivo ativo: (nenhum)");
        archiveTitle.clear();
        SetLocation(L"");
        SetFormat(L"");
        SetWindowTextW(search, L"");
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(L"Nenhum pacote"));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(L"Tamanho: 0 B"));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 2, reinterpret_cast<LPARAM>(L"Itens: 0"));
    }
    ShowWindow(GetDlgItem(parent, IDC_PROGRESS), isWorking ? SW_SHOW : SW_HIDE);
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
        return CDRF_NOTIFYITEMDRAW;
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
    if (draw->dwItemSpec == ID_MENU_UNPACK_SELECTED || draw->dwItemSpec == ID_MENU_INFO || draw->dwItemSpec == ID_MENU_ABOUT) {
        HPEN divider = CreatePen(PS_SOLID, 1, UiTheme::Border);
        HGDIOBJ old = SelectObject(draw->hdc, divider);
        MoveToEx(draw->hdc, draw->rc.left, draw->rc.top + Scale(14), nullptr);
        LineTo(draw->hdc, draw->rc.left, draw->rc.bottom - Scale(14));
        SelectObject(draw->hdc, old); DeleteObject(divider);
    }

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
            (rect.left + rect.right - Scale(32)) / 2, rect.top + Scale(8), Scale(32), enabled);
    }
    RECT textRect = { rect.left + Scale(4), rect.top + Scale(46), rect.right - Scale(4), rect.bottom - Scale(6) };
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
    if (item->CtlID != IDC_UI_OPEN) return false;
    RECT rect = item->rcItem;
    FillRect(item->hDC, &rect, panelBrush);
    const COLORREF color = item->itemState & ODS_DISABLED ? RGB(109, 119, 134) :
        (item->itemState & ODS_SELECTED ? RGB(0, 77, 175) : blue);
    Rounded(item->hDC, rect, color, color, Scale(12));
    Text(item->hDC, bold, RGB(255, 255, 255), L"Abrir arquivo...", rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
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

void ModernUi::PaintEmpty(HWND window) {
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT rect;
    GetClientRect(window, &rect);
    FillRect(dc, &rect, panelBrush);
    const EmptyLayout layout = GetEmptyLayout(rect.bottom);
    if (illustration) {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        Gdiplus::ImageAttributes attributes;
        attributes.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        const Gdiplus::Rect destination((rect.right - layout.imageWidth) / 2, layout.imageTop,
            layout.imageWidth, layout.imageHeight);
        graphics.DrawImage(illustration, destination, illustrationBounds.left, illustrationBounds.top,
            illustrationBounds.right - illustrationBounds.left, illustrationBounds.bottom - illustrationBounds.top,
            Gdiplus::UnitPixel, &attributes);
    }
    RECT title = { Scale(12), layout.titleTop, rect.right - Scale(12), layout.titleTop + layout.titleHeight };
    Text(dc, heading, ink, L"Nenhum arquivo aberto", title, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    RECT description = { Scale(20), layout.descriptionTop, rect.right - Scale(20), layout.descriptionTop + layout.descriptionHeight };
    Text(dc, font, muted, L"Abra um arquivo para visualizar, extrair ou gerenciar seu conteúdo.", description, DT_CENTER | DT_WORDBREAK);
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
    const bool panel = control == fileTitle || control == treeTitle;
    SetBkColor(dc, input ? UiTheme::Surface : (panel ? UiTheme::Panel : UiTheme::Background));
    SetTextColor(dc, control == subtitle || control == searchLabel ? muted : ink);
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
        searchRect.left -= Scale(8);
        searchRect.top = searchIcon.top;
        searchRect.right = searchIcon.right;
        searchRect.bottom = searchIcon.bottom;
        Rounded(dc, searchRect, UiTheme::Surface, UiTheme::Border, Scale(8));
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

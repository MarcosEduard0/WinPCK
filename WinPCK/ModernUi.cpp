#include "tlib.h"
#include "resource.h"
#include "ModernUi.h"
#include <uxtheme.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <initializer_list>
#include <gdiplus.h>
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {
    const COLORREF ink = RGB(30, 45, 66);
    const COLORREF muted = RGB(100, 116, 139);
    const COLORREF blue = RGB(0, 103, 220);
    const COLORREF background = RGB(247, 250, 254);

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
        case ID_MENU_SEARCH: {
            LinearGradientBrush glass(Point(3, 3), Point(21, 21), Color(230, 255, 255, 255), color(193, 229, 255));
            Pen rim(color(16, 128, 219), 2.7f), handle(color(9, 108, 200), 4.0f);
            handle.SetEndCap(LineCapRound);
            graphics.DrawLine(&handle, 21, 21, 29, 29);
            graphics.FillEllipse(&glass, 3, 3, 20, 20);
            graphics.DrawEllipse(&rim, 3, 3, 20, 20);
            Pen reflection(Color(220, 255, 255, 255), 1.5f);
            graphics.DrawArc(&reflection, 6, 6, 14, 14, 200, 105);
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
    delete illustration;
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
    font = UiFont(Scale(14), FW_NORMAL);
    bold = UiFont(Scale(14), FW_SEMIBOLD);
    heading = UiFont(Scale(26), FW_SEMIBOLD);

    auto label = [&](const wchar_t* text, int id) {
        return CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SS_CENTERIMAGE,
            0, 0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
    };
    brand = label(L"WinPCK", IDC_UI_BRAND);
    subtitle = label(L"Explorador de arquivos PCK", IDC_UI_SUBTITLE);
    fileTitle = label(L"Arquivo: (nenhum)", IDC_UI_FILETITLE);
    search = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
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
    for (HWND control : { subtitle, fileTitle, search, GetDlgItem(parent, IDC_LIST),
        GetDlgItem(parent, IDC_STATUS), toolbar })
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    SendMessageW(brand, WM_SETFONT, reinterpret_cast<WPARAM>(heading), TRUE);
    SendMessageW(fileTitle, WM_SETFONT, reinterpret_cast<WPARAM>(bold), TRUE);
    HWND list = GetDlgItem(parent, IDC_LIST);
    SetWindowLongPtrW(list, GWL_STYLE, GetWindowLongPtrW(list, GWL_STYLE) | WS_CLIPSIBLINGS);
    SetWindowTheme(list, L"Explorer", nullptr);
    ListView_SetBkColor(list, RGB(255, 255, 255));
    ListView_SetTextColor(list, ink);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* columns[] = { L"Nome", L"Tamanho atual", L"Tamanho compactado", L"Taxa" };
    for (int i = 0; i < 4; ++i) {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT;
        column.pszText = const_cast<wchar_t*>(columns[i]);
        ListView_SetColumn(list, i, &column);
    }
    SetWindowTheme(toolbar, L"", L"");
    SetWindowLongPtrW(toolbar, GWL_STYLE, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS |
        CCS_NORESIZE | CCS_NOPARENTALIGN | CCS_NODIVIDER | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | TBSTYLE_WRAPABLE);
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(Scale(98), Scale(88)));
    SendMessageW(toolbar, TB_SETMAXTEXTROWS, 2, 0);
    SendMessageW(toolbar, TB_SETPADDING, 0, MAKELPARAM(Scale(14), Scale(12)));

    SetToolbarCaptions();
    // Set this last: text and padding changes recalculate the native button height.
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(Scale(98), Scale(88)));
    initialized = true;
    RECT rect;
    GetClientRect(parent, &rect);
    Layout(rect.right, rect.bottom);
    Update(false, false);
}

void ModernUi::SetToolbarCaptions() {
    struct Caption { UINT id; const wchar_t* text; };
    const Caption captions[] = {
        {ID_MENU_OPEN, L"Abrir arquivo"}, {ID_MENU_NEW, L"Novo"}, {ID_MENU_CLOSE, L"Fechar"},
        {ID_MENU_UNPACK_SELECTED, L"Extrair selecionado"}, {ID_MENU_UNPACK_ALL, L"Extrair tudo"},
        {ID_MENU_ADD, L"Adicionar arquivos"}, {ID_MENU_REBUILD, L"Organizar e reconstruir"},
        {ID_MENU_INFO, L"Informações"}, {ID_MENU_SEARCH, L"Localizar"},
        {ID_MENU_COMPRESS_OPT, L"Opções de compressão"}, {ID_MENU_ABOUT, L"Sobre"},
        {ID_MENU_EXIT, L"Sair"}
    };
    for (const auto& caption : captions) {
        TBBUTTONINFOW info = { sizeof(info) };
        info.dwMask = TBIF_TEXT | TBIF_SIZE;
        info.cx = static_cast<WORD>(Scale(caption.id == ID_MENU_REBUILD ? 124 : 98));
        info.pszText = const_cast<wchar_t*>(caption.text);
        SendMessageW(toolbar, TB_SETBUTTONINFOW, caption.id, reinterpret_cast<LPARAM>(&info));
    }
}

void ModernUi::Layout(int width, int height) {
    if (!initialized || width <= 0 || height <= 0) return;
    auto move = [](HWND child, int x, int y, int w, int h) {
        SetWindowPos(child, nullptr, x, y, max(1, w), max(1, h), SWP_NOZORDER | SWP_NOACTIVATE);
    };
    const int pad = Scale(16), top = Scale(62), statusHeight = Scale(30);
    move(brand, pad, Scale(7), Scale(130), Scale(35));
    move(subtitle, Scale(156), Scale(13), max(0, width - Scale(530)), Scale(28));
    move(search, width - Scale(334), Scale(13), Scale(318), Scale(32));
    move(toolbar, pad, top, width - pad * 2, Scale(88));
    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    int toolbarHeight = Scale(88);
    const int count = static_cast<int>(SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0));
    for (int i = 0; i < count; ++i) {
        RECT button;
        if (SendMessageW(toolbar, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&button)))
            toolbarHeight = max(toolbarHeight, static_cast<int>(button.bottom));
    }
    move(toolbar, pad, top, width - pad * 2, toolbarHeight);
    const int titleY = top + toolbarHeight + Scale(12);
    move(fileTitle, pad + Scale(8), titleY, width - pad * 2 - Scale(16), Scale(36));
    const int listY = titleY + Scale(42);
    const int listHeight = max(Scale(40), height - listY - statusHeight - Scale(12));
    HWND list = GetDlgItem(parent, IDC_LIST);
    move(list, pad, listY, width - pad * 2, listHeight);
    ListView_SetColumnWidth(list, 0, max(Scale(180), width - pad * 2 - Scale(460)));
    ListView_SetColumnWidth(list, 1, Scale(150));
    ListView_SetColumnWidth(list, 2, Scale(210));
    ListView_SetColumnWidth(list, 3, Scale(90));
    RECT header;
    GetWindowRect(ListView_GetHeader(list), &header);
    const int headerHeight = header.bottom - header.top;
    move(empty, pad + 1, listY + headerHeight, width - pad * 2 - 2, listHeight - headerHeight - 1);
    const EmptyLayout emptyLayout = GetEmptyLayout(listHeight - headerHeight - 1);
    move(openButton, (width - Scale(264)) / 2, listY + headerHeight + emptyLayout.buttonTop,
        Scale(264), emptyLayout.buttonHeight);
    HWND status = GetDlgItem(parent, IDC_STATUS);
    move(status, 0, height - statusHeight, width, statusHeight);
    const int parts[] = { Scale(215), Scale(400), Scale(535), max(Scale(560), width - Scale(260)), -1 };
    SendMessageW(status, SB_SETPARTS, 5, reinterpret_cast<LPARAM>(parts));
    move(GetDlgItem(parent, IDC_PROGRESS), pad, height - statusHeight - Scale(5), width - pad * 2, Scale(4));
    if (!archiveOpen) RaiseEmptyState();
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
        SetWindowTextW(fileTitle, L"Arquivo: (nenhum)");
        SetWindowTextW(search, L"");
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(L"Nenhum arquivo aberto"));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(L"Tamanho: 0 B"));
        SendDlgItemMessageW(parent, IDC_STATUS, SB_SETTEXTW, 2, reinterpret_cast<LPARAM>(L"Itens: 0"));
    }
    ShowWindow(GetDlgItem(parent, IDC_PROGRESS), isWorking ? SW_SHOW : SW_HIDE);
    InvalidateRect(toolbar, nullptr, FALSE);
}

void ModernUi::SetArchiveTitle(const wchar_t* title) {
    if (fileTitle) {
        std::wstring text = L"Arquivo: ";
        text += title;
        SetWindowTextW(fileTitle, text.c_str());
        SetWindowTextW(search, L"");
    }
}

LRESULT ModernUi::DrawToolbar(NMCUSTOMDRAW* draw) {
    if (draw->dwDrawStage == CDDS_PREPAINT) {
        RECT client;
        GetClientRect(toolbar, &client);
        FillBackground(draw->hdc, client);
        return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
    }
    if (draw->dwDrawStage == CDDS_POSTPAINT) {
        // Replace native raised separators with a single subtle line.
        const int count = static_cast<int>(SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0));
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(211, 222, 236));
        HGDIOBJ oldPen = SelectObject(draw->hdc, pen);
        for (int i = 0; i < count; ++i) {
            TBBUTTON button = {};
            SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button));
            if (!(button.fsStyle & BTNS_SEP)) continue;
            RECT rect;
            SendMessageW(toolbar, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rect));
            FillBackground(draw->hdc, rect);
            if (rect.bottom - rect.top > rect.right - rect.left) {
                const int x = (rect.left + rect.right) / 2;
                MoveToEx(draw->hdc, x, rect.top + Scale(14), nullptr);
                LineTo(draw->hdc, x, rect.bottom - Scale(14));
            }
        }
        SelectObject(draw->hdc, oldPen);
        DeleteObject(pen);
        return CDRF_DODEFAULT;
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
        Rounded(draw->hdc, rect, primary ? blue : RGB(226, 239, 255),
            primary ? blue : RGB(169, 204, 244), Scale(10));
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
    RECT textRect = { rect.left + Scale(4), rect.top + Scale(44), rect.right - Scale(4), rect.bottom - Scale(2) };
    Text(draw->hdc, bold, !enabled ? RGB(148, 163, 184) : (primary ? RGB(255, 255, 255) : ink),
        caption, textRect, DT_CENTER | DT_WORDBREAK);
    if (draw->uItemState & CDIS_FOCUS) DrawFocusRect(draw->hdc, &rect);
    return CDRF_SKIPDEFAULT;
}

bool ModernUi::DrawButton(const DRAWITEMSTRUCT* item) {
    if (item->CtlID != IDC_UI_OPEN) return false;
    RECT rect = item->rcItem;
    FillRect(item->hDC, &rect, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    const COLORREF color = item->itemState & ODS_DISABLED ? RGB(148, 163, 184) :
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
    FillRect(dc, &rect, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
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

#pragma once
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <memory>
#include "UiTheme.h"

namespace Gdiplus { class Bitmap; }

// Presentation only: archive operations remain in TInstDlg and pckdll.
class ModernUi
{
public:
    static constexpr UINT_PTR RefreshTimer = 101;
    ~ModernUi();
    void Initialize(HWND parent);
    void Layout(int width, int height);
    void Update(bool archiveOpen, bool working);
    void Refresh(bool isOpen, bool isWorking) { stateKnown = false; Update(isOpen, isWorking); }
    void SetArchiveTitle(const wchar_t* title);
    bool DrawButton(const DRAWITEMSTRUCT* item);
    bool DrawMenu(const DRAWITEMSTRUCT* item);
    bool MeasureMenu(MEASUREITEMSTRUCT* item);
    bool ColorControl(UINT message, HDC dc, HWND control, HBRUSH* brush);
    void PaintHost();
    LRESULT DrawToolbar(NMCUSTOMDRAW* draw);
    LRESULT DrawTree(NMTVCUSTOMDRAW* draw);
    HWND Search() const { return search; }
    HWND Tree() const { return tree; }
    HMENU ContextMenu() const;
    HFONT Font() const { return font; }
    void SetLocation(const std::wstring& relativePath);
    void SetFormat(const wchar_t* format);
    void SetNavigation(bool back, bool forward, bool up);
    void ToggleSidebar();
    bool ToggleDarkMode();
    const std::wstring& BreadcrumbTarget() const { return breadcrumbTarget; }
    int Scale(int value) const { return MulDiv(value, dpi, 96); }

private:
    HWND parent = nullptr, toolbar = nullptr, search = nullptr;
    HWND brand = nullptr, subtitle = nullptr, fileTitle = nullptr;
    HWND empty = nullptr, openButton = nullptr;
    HWND tree = nullptr, treeTitle = nullptr, badge = nullptr, breadcrumb = nullptr;
    HWND backButton = nullptr, forwardButton = nullptr, upButton = nullptr, sidebarButton = nullptr;
    HWND searchLabel = nullptr, searchButton = nullptr;
    HBRUSH backgroundBrush = nullptr, panelBrush = nullptr, surfaceBrush = nullptr;
    HIMAGELIST treeImages = nullptr;
    HMENU contextMenu = nullptr;
    bool sidebarVisible = true;
    bool canBack = false, canForward = false, canUp = false;
    std::wstring archiveTitle, relativeLocation, breadcrumbTarget;
    struct Crumb { std::wstring text, path; RECT bounds; };
    std::vector<Crumb> crumbs;
    struct MenuLabel { std::wstring text; bool topLevel, submenu; };
    std::vector<std::unique_ptr<MenuLabel>> menuLabels;
    HFONT font = nullptr, bold = nullptr, heading = nullptr;
    HFONT menuFont = nullptr;
    ULONG_PTR graphicsToken = 0;
    Gdiplus::Bitmap* illustration = nullptr;
    RECT illustrationBounds = { 0, 0, 1, 1 };
    int dpi = 96;
    bool initialized = false, archiveOpen = false, working = false;
    bool stateKnown = false;
    void SetToolbarCaptions();
    void RaiseEmptyState();
    void ThemeMenu(HMENU menu, bool topLevel);
    void ApplyTheme(bool dark);
    void PaintHeader(HWND window, HDC dc);
    void PaintStatus(HWND window, HDC dc);
    void PaintBreadcrumb(HWND window, HDC dc);
    static LRESULT CALLBACK HeaderProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    static LRESULT CALLBACK StatusProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    static LRESULT CALLBACK BreadcrumbProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    void LoadIllustration();
    struct EmptyLayout {
        int imageWidth, imageHeight, imageTop, titleTop, titleHeight;
        int descriptionTop, descriptionHeight, buttonTop, buttonHeight, hintTop, hintHeight;
    };
    EmptyLayout GetEmptyLayout(int height) const;
    static LRESULT CALLBACK EmptyProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    void PaintEmpty(HWND window);
};

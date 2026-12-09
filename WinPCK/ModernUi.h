#pragma once
#include <windows.h>
#include <commctrl.h>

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
    LRESULT DrawToolbar(NMCUSTOMDRAW* draw);
    HWND Search() const { return search; }
    int Scale(int value) const { return MulDiv(value, dpi, 96); }

private:
    HWND parent = nullptr, toolbar = nullptr, search = nullptr;
    HWND brand = nullptr, subtitle = nullptr, fileTitle = nullptr;
    HWND empty = nullptr, openButton = nullptr;
    HFONT font = nullptr, bold = nullptr, heading = nullptr;
    ULONG_PTR graphicsToken = 0;
    Gdiplus::Bitmap* illustration = nullptr;
    RECT illustrationBounds = { 0, 0, 1, 1 };
    int dpi = 96;
    bool initialized = false, archiveOpen = false, working = false;
    bool stateKnown = false;
    void SetToolbarCaptions();
    void RaiseEmptyState();
    void LoadIllustration();
    struct EmptyLayout {
        int imageWidth, imageHeight, imageTop, titleTop, titleHeight;
        int descriptionTop, descriptionHeight, buttonTop, buttonHeight, hintTop, hintHeight;
    };
    EmptyLayout GetEmptyLayout(int height) const;
    static LRESULT CALLBACK EmptyProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    void PaintEmpty(HWND window);
};

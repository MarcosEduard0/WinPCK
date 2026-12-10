#pragma once
#include <windows.h>

namespace UiTheme {
    inline bool Dark = false;
    inline COLORREF Background = RGB(241, 245, 250);
    inline COLORREF Panel = RGB(255, 255, 255);
    inline COLORREF Surface = RGB(234, 240, 247);
    inline COLORREF Border = RGB(199, 209, 222);
    inline COLORREF Text = RGB(30, 45, 66);
    inline COLORREF Muted = RGB(83, 100, 121);
    inline COLORREF Alternate = RGB(246, 248, 252);
    inline COLORREF Selection = RGB(212, 234, 252);
    inline COLORREF Accent = RGB(0, 112, 190);
    inline COLORREF Success = RGB(32, 116, 65);

    inline void SetDark(bool dark) {
        Dark = dark;
        Background = dark ? RGB(28, 31, 37) : RGB(241, 245, 250);
        Panel = dark ? RGB(37, 40, 46) : RGB(255, 255, 255);
        Surface = dark ? RGB(46, 50, 58) : RGB(234, 240, 247);
        Border = dark ? RGB(61, 67, 77) : RGB(199, 209, 222);
        Text = dark ? RGB(234, 237, 242) : RGB(30, 45, 66);
        Muted = dark ? RGB(158, 166, 178) : RGB(83, 100, 121);
        Alternate = dark ? RGB(42, 45, 52) : RGB(246, 248, 252);
        Selection = dark ? RGB(29, 70, 92) : RGB(212, 234, 252);
        Accent = dark ? RGB(43, 165, 220) : RGB(0, 112, 190);
        Success = dark ? RGB(112, 195, 148) : RGB(32, 116, 65);
    }
}

#pragma once
#include <string>
#include <cwchar>
#include <cstdint>

namespace BrowserText {
    inline std::wstring Number(uint64_t value) {
        std::wstring result = std::to_wstring(value);
        for (int position = static_cast<int>(result.size()) - 3; position > 0; position -= 3)
            result.insert(position, 1, L'.');
        return result;
    }
    inline std::wstring Size(uint64_t value) {
        if (value < 1024) return Number(value) + L" B";
        const wchar_t* units[] = { L"KB", L"MB", L"GB", L"TB" };
        double scaled = value / 1024.0;
        int unit = 0;
        while (scaled >= 1024.0 && unit < 3) { scaled /= 1024.0; ++unit; }
        wchar_t text[64];
        swprintf_s(text, L"%.2f %s", scaled, units[unit]);
        std::wstring result = text;
        const size_t decimal = result.find(L'.');
        if (decimal != std::wstring::npos) result[decimal] = L',';
        return result;
    }
}

// Optional in-process UI regression: /p:WinPckUiSmokeTest=true, Debug only.
// Run from the solution directory with build/dark-fixture/configs.pck.
// The test only inspects the application that links it; it never injects into other processes.
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <cwchar>
#include "../WinPCK/resource.h"

namespace {
    FILE* report = nullptr;
    HWND mainWindow = nullptr;
    int phase = 0, attempts = 0;
    bool failed = false;

    BOOL CALLBACK FindMain(HWND window, LPARAM) {
        DWORD process = 0;
        GetWindowThreadProcessId(window, &process);
        wchar_t title[128] = {};
        GetWindowTextW(window, title, 128);
        if (process == GetCurrentProcessId() && wcsncmp(title, L"WinPCK 64bit", 12) == 0) mainWindow = window;
        return TRUE;
    }

    void Check(bool condition, const char* name) {
        if (report) { fprintf(report, "%s %s\n", condition ? "PASS" : "FAIL", name); fflush(report); }
        if (!condition) failed = true;
    }

    bool Shown(int id) {
        // The runner starts its own window hidden; inspect each child's visibility.
        return (GetWindowLongPtrW(GetDlgItem(mainWindow, id), GWL_STYLE) & WS_VISIBLE) != 0;
    }

    void CALLBACK Tick(HWND, UINT, UINT_PTR timer, DWORD) {
        if (!mainWindow) EnumWindows(FindMain, 0);
        HWND list = mainWindow ? GetDlgItem(mainWindow, IDC_LIST) : nullptr;
        HWND edit = mainWindow ? GetDlgItem(mainWindow, IDC_UI_SEARCH) : nullptr;
        if (!list || !ListView_GetItemCount(list)) {
            if (++attempts < 100) return;
            fopen_s(&report, "build/dark-native-smoke.log", "w");
            Check(false, "fixture_ready");
            if (report) fclose(report);
            KillTimer(nullptr, timer);
            return;
        }
        if (!phase) {
            fopen_s(&report, "build/dark-native-smoke.log", "w");
            Check(Header_GetItemCount(ListView_GetHeader(list)) == 6, "six_real_columns");
            SetWindowTextW(edit, L"element_client");
            PostMessageW(edit, WM_KEYDOWN, VK_RETURN, 1);
            phase = 1;
            return;
        }
        if (phase == 1) {
            wchar_t name[512] = {}, type[128] = {}, path[512] = {}, status[1024] = {};
            ListView_GetItemText(list, 1, 0, name, 512);
            ListView_GetItemText(list, 1, 1, type, 128);
            ListView_GetItemText(list, 1, 5, path, 512);
            SendDlgItemMessageW(mainWindow, IDC_STATUS, SB_GETTEXTW, 4, reinterpret_cast<LPARAM>(status));
            Check(ListView_GetItemCount(list) == 2 && wcsstr(name, L"element_client.cfg"), "enter_filters_real_file");
            Check(wcscmp(type, L"Arquivo CFG") == 0, "file_type_from_extension");
            Check(wcscmp(path, L"/root/configs/") == 0, "real_internal_path");
            Check(wcsstr(status, L"1 arquivo(s)") != nullptr, "search_count_excludes_parent_row");
            PostMessageW(edit, WM_KEYDOWN, VK_ESCAPE, 1);
            phase = 2;
            return;
        }
        if (phase == 2) {
            wchar_t name[128] = {};
            ListView_GetItemText(list, 1, 0, name, 128);
            Check(GetWindowTextLengthW(edit) == 0 && wcscmp(name, L"root") == 0, "escape_restores_root");
            wchar_t longQuery[256];
            for (int i = 0; i < 255; ++i) longQuery[i] = L'x';
            longQuery[255] = 0;
            SetWindowTextW(edit, longQuery);
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_SEARCH_RUN, 0);
            Check(ListView_GetItemCount(list) == 1, "long_query_does_not_crash");
            SetWindowTextW(edit, L"gshop");
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_SEARCH_RUN, 0);
            NMLISTVIEW sort = {};
            sort.hdr.hwndFrom = list;
            sort.hdr.idFrom = IDC_LIST;
            sort.hdr.code = LVN_COLUMNCLICK;
            sort.iSubItem = 2; // Actual size, after inserting the Type column.
            SendMessageW(mainWindow, WM_NOTIFY, IDC_LIST, reinterpret_cast<LPARAM>(&sort));
            ListView_GetItemText(list, 1, 0, name, 128);
            Check(ListView_GetItemCount(list) == 3 && wcsstr(name, L"gshop_sev.data"), "actual_size_sort_ascending");
            SendMessageW(mainWindow, WM_NOTIFY, IDC_LIST, reinterpret_cast<LPARAM>(&sort));
            ListView_GetItemText(list, 1, 0, name, 128);
            Check(wcsstr(name, L"gshop.data") != nullptr, "actual_size_sort_descending");
            sort.iSubItem = 0;
            SendMessageW(mainWindow, WM_NOTIFY, IDC_LIST, reinterpret_cast<LPARAM>(&sort));
            SetWindowTextW(edit, L"element_client");
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_SEARCH_RUN, 0);
            ListView_SetItemState(list, 1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            wchar_t crumb[1024] = {};
            GetDlgItemTextW(mainWindow, IDC_UI_BREADCRUMB, crumb, 1024);
            Check(wcsstr(crumb, L"element_client.cfg") != nullptr, "selection_updates_breadcrumb");
            const COLORREF originalBackground = ListView_GetBkColor(list);
            const UINT originalThemeCheck = GetMenuState(GetMenu(mainWindow), ID_UI_DARK_MODE, MF_BYCOMMAND) & MF_CHECKED;
            HWND toolbar = GetDlgItem(mainWindow, IDC_TOOLBAR);
            RECT themeButton = {};
            Check(SendMessageW(toolbar, TB_COMMANDTOINDEX, ID_MENU_SEARCH, 0) >= 0 &&
                SendMessageW(toolbar, TB_GETRECT, ID_UI_DARK_MODE, reinterpret_cast<LPARAM>(&themeButton)),
                "toolbar_has_find_and_theme");
            const UINT expected[] = { ID_MENU_OPEN, ID_MENU_NEW, ID_MENU_CLOSE, 0,
                ID_MENU_UNPACK_SELECTED, ID_MENU_UNPACK_ALL, ID_MENU_ADD, ID_MENU_REBUILD, 0,
                ID_MENU_INFO, ID_MENU_SEARCH, ID_MENU_COMPRESS_OPT, 0,
                ID_UI_DARK_MODE, ID_MENU_ABOUT, ID_MENU_EXIT };
            bool ordered = SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0) == _countof(expected);
            for (int i = 0; i < _countof(expected); ++i) {
                TBBUTTON button = {};
                SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button));
                ordered = ordered && button.idCommand == expected[i] &&
                    (expected[i] != 0 || (button.fsStyle & BTNS_SEP));
            }
            Check(ordered, "toolbar_command_order_and_three_separators");
            const LPARAM click = MAKELPARAM((themeButton.left + themeButton.right) / 2,
                (themeButton.top + themeButton.bottom) / 2);
            SendMessageW(toolbar, WM_LBUTTONDOWN, MK_LBUTTON, click);
            SendMessageW(toolbar, WM_LBUTTONUP, 0, click);
            Check(ListView_GetBkColor(list) != originalBackground, "theme_switch_changes_palette");
            wchar_t themeCaption[64] = {};
            SendMessageW(toolbar, TB_GETBUTTONTEXTW, ID_UI_DARK_MODE, reinterpret_cast<LPARAM>(themeCaption));
            Check(wcscmp(themeCaption, originalThemeCheck ? L"Tema escuro" : L"Tema claro") == 0,
                "toolbar_caption_shows_next_theme");
            Check((GetMenuState(GetMenu(mainWindow), ID_UI_DARK_MODE, MF_BYCOMMAND) & MF_CHECKED) != originalThemeCheck,
                "theme_menu_reflects_selection");
            Check(TreeView_GetBkColor(GetDlgItem(mainWindow, IDC_UI_TREE)) == ListView_GetBkColor(list),
                "theme_applies_to_tree_and_table");
            wchar_t afterTheme[1024] = {};
            GetDlgItemTextW(mainWindow, IDC_UI_BREADCRUMB, afterTheme, 1024);
            Check(ListView_GetItemCount(list) == 2 && ListView_GetNextItem(list, -1, LVNI_SELECTED) == 1 &&
                GetWindowTextLengthW(edit) > 0 && wcscmp(crumb, afterTheme) == 0, "theme_preserves_search_selection_and_path");
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_DARK_MODE, 0);
            Check(ListView_GetBkColor(list) == originalBackground, "theme_switch_restores_palette");
            SendMessageW(mainWindow, WM_COMMAND, ID_MENU_CLOSE, 0);
            Check(ListView_GetItemCount(list) == 0 && TreeView_GetCount(GetDlgItem(mainWindow, IDC_UI_TREE)) == 0,
                "close_clears_table_and_tree");
            Check(Shown(IDC_UI_OPEN) && Shown(ID_MENU_NEW) && Shown(IDC_UI_TREE_EMPTY),
                "empty_state_has_both_actions_and_tree_hint");
            wchar_t emptyTitle[128] = {};
            SendDlgItemMessageW(mainWindow, IDC_STATUS, SB_GETTEXTW, 0, reinterpret_cast<LPARAM>(emptyTitle));
            Check(wcscmp(emptyTitle, L"Nenhum arquivo aberto") == 0, "empty_status_names_no_open_file");
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_TOGGLE_SIDEBAR, 0);
            Check(!Shown(IDC_UI_TREE_EMPTY), "collapsed_sidebar_hides_empty_hint");
            SendMessageW(mainWindow, WM_COMMAND, ID_UI_TOGGLE_SIDEBAR, 0);
            if (report) { fprintf(report, "%s\n", failed ? "RESULT FAIL" : "RESULT PASS"); fclose(report); report = nullptr; }
            KillTimer(nullptr, timer);
        }
    }

    struct RegisterTest { RegisterTest() { SetTimer(nullptr, 0, 150, Tick); } } registerTest;
}

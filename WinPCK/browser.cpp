// Archive navigation and UI metadata. The backend retains the PCK operations.
#include "tlib.h"
#include "resource.h"
#include "winmain.h"
#include "BrowserText.h"
#include <algorithm>
#include <cwctype>

namespace {
    std::wstring EntryPath(const PCK_UNIFIED_FILE_ENTRY* entry) {
        if (!entry) return L"";
        if (entry->entryType == PCK_ENTRY_TYPE_INDEX)
            return std::wstring(entry->szName, wcsnlen_s(entry->szName, MAX_PATH_PCK_260));
        wchar_t path[MAX_PATH_PCK_260] = {};
        if (!pck_getNodeRelativePath(path, entry)) return L"";
        return path;
    }
    std::wstring WithoutTrailingSlash(std::wstring path) {
        while (!path.empty() && (path.back() == L'\\' || path.back() == L'/')) path.pop_back();
        return path;
    }
    struct Folder {
        std::wstring name;
        const PCK_UNIFIED_FILE_ENTRY* entry;
    };
    void CollectFolder(void* tag, int, const wchar_t* name, int type, uint64_t, uint64_t, void* entry) {
        if ((type & PCK_ENTRY_TYPE_FOLDER) && !(type & PCK_ENTRY_TYPE_DOTDOT))
            static_cast<std::vector<Folder>*>(tag)->push_back({ name, static_cast<const PCK_UNIFIED_FILE_ENTRY*>(entry) });
    }
}

void TInstDlg::ResetBrowser() {
    m_syncTree = true;
    m_updatingBrowser = true;
    ListView_DeleteAllItems(GetDlgItem(IDC_LIST));
    TreeView_DeleteAllItems(m_ui.Tree());
    m_loadedTreeItems.clear();
    m_browserRoot = nullptr;
    m_navigationHistory.clear();
    m_navigationIndex = -1;
    m_currentNodeOnShow = nullptr;
    m_iListHotItem = -1;
    m_syncTree = false;
    m_updatingBrowser = false;
    m_ui.SetNavigation(false, false, false);
    m_ui.SetLocation(L"");
}

void TInstDlg::InitializeBrowser() {
    ResetBrowser();
    if (!pck_IsValidPck()) return;
    const wchar_t* title = wcsrchr(m_Filename, L'\\');
    title = title ? title + 1 : m_Filename;
    TVINSERTSTRUCTW insert = {};
    insert.hParent = TVI_ROOT;
    insert.hInsertAfter = TVI_LAST;
    insert.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    insert.item.pszText = const_cast<wchar_t*>(title);
    insert.item.lParam = reinterpret_cast<LPARAM>(pck_getRootNode());
    insert.item.cChildren = 1;
    insert.item.iImage = insert.item.iSelectedImage = 0;
    m_syncTree = true;
    m_browserRoot = TreeView_InsertItem(m_ui.Tree(), &insert);
    FillTreeItem(m_browserRoot);
    TreeView_Expand(m_ui.Tree(), m_browserRoot, TVE_EXPAND);
    TreeView_SelectItem(m_ui.Tree(), m_browserRoot);
    m_syncTree = false;
    m_ui.SetFormat(pck_GetCurrentVersionName());
    m_ui.Refresh(true, pck_isThreadWorking() != FALSE);
}

void TInstDlg::FillTreeItem(HTREEITEM item) {
    if (!item || !pck_IsValidPck() || m_loadedTreeItems.count(item)) return;
    TVITEMW current = {};
    current.mask = TVIF_PARAM;
    current.hItem = item;
    if (!TreeView_GetItem(m_ui.Tree(), &current) || !current.lParam) return;
    std::vector<Folder> folders;
    pck_listByNode(reinterpret_cast<const PCK_UNIFIED_FILE_ENTRY*>(current.lParam), &folders, CollectFolder);
    for (const Folder& folder : folders) {
        TVINSERTSTRUCTW insert = {};
        insert.hParent = item;
        insert.hInsertAfter = TVI_LAST;
        insert.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
        insert.item.pszText = const_cast<wchar_t*>(folder.name.c_str());
        insert.item.lParam = reinterpret_cast<LPARAM>(folder.entry);
        insert.item.cChildren = pck_getFoldersCountInEntry(folder.entry) > 0 ? 1 : 0;
        insert.item.iImage = insert.item.iSelectedImage = 1;
        TreeView_InsertItem(m_ui.Tree(), &insert);
    }
    m_loadedTreeItems.insert(item);
    TVITEMW complete = {}; complete.mask = TVIF_CHILDREN; complete.hItem = item;
    complete.cChildren = folders.empty() ? 0 : 1;
    TreeView_SetItem(m_ui.Tree(), &complete);
}

BOOL TInstDlg::BrowserTreeNotify(NMHDR* notification) {
    if (notification->code == NM_CUSTOMDRAW)
        return static_cast<BOOL>(m_ui.DrawTree(reinterpret_cast<NMTVCUSTOMDRAW*>(notification)));
    if (!pck_IsValidPck() || pck_isThreadWorking() || m_syncTree) return FALSE;
    auto tree = reinterpret_cast<NMTREEVIEWW*>(notification);
    if (notification->code == TVN_ITEMEXPANDINGW && tree->action == TVE_EXPAND)
        FillTreeItem(tree->itemNew.hItem);
    if (notification->code == TVN_SELCHANGEDW && tree->itemNew.lParam)
        ShowPckFiles(reinterpret_cast<const PCK_UNIFIED_FILE_ENTRY*>(tree->itemNew.lParam));
    return FALSE;
}

void TInstDlg::BrowserLocationChanged(const PCK_UNIFIED_FILE_ENTRY* node) {
    const std::wstring path = WithoutTrailingSlash(EntryPath(node));
    wcsncpy_s(m_FolderBrowsed, path.c_str(), _TRUNCATE);
    if (!m_replayingHistory && (m_navigationIndex < 0 || m_navigationHistory[m_navigationIndex] != path)) {
        m_navigationHistory.resize(m_navigationIndex + 1);
        m_navigationHistory.push_back(path);
        m_navigationIndex = static_cast<int>(m_navigationHistory.size()) - 1;
    }
    m_ui.SetLocation(path);
    m_ui.SetNavigation(m_navigationIndex > 0, m_navigationIndex + 1 < static_cast<int>(m_navigationHistory.size()), !path.empty());
    if (!m_browserRoot) return;
    m_syncTree = true;
    HTREEITEM selected = m_browserRoot;
    size_t start = 0;
    while (start < path.size()) {
        const size_t end = path.find(L'\\', start);
        const std::wstring part = path.substr(start, end == std::wstring::npos ? end : end - start);
        FillTreeItem(selected);
        HTREEITEM child = TreeView_GetChild(m_ui.Tree(), selected), found = nullptr;
        while (child) {
            wchar_t name[MAX_PATH_PCK_260] = {};
            TVITEMW item = {}; item.mask = TVIF_TEXT; item.hItem = child; item.pszText = name; item.cchTextMax = MAX_PATH_PCK_260;
            TreeView_GetItem(m_ui.Tree(), &item);
            if (part == name) { found = child; break; }
            child = TreeView_GetNextSibling(m_ui.Tree(), child);
        }
        if (!found) break;
        TreeView_Expand(m_ui.Tree(), selected, TVE_EXPAND);
        selected = found;
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    TreeView_SelectItem(m_ui.Tree(), selected);
    TreeView_EnsureVisible(m_ui.Tree(), selected);
    m_syncTree = false;
}

void TInstDlg::NavigatePath(const std::wstring& path) {
    if (!pck_IsValidPck() || pck_isThreadWorking()) return;
    std::wstring normalized = WithoutTrailingSlash(path);
    const auto entry = normalized.empty() ? pck_getRootNode() : pck_getFileEntryByPath(&normalized[0]);
    if (!entry || !(entry->entryType & PCK_ENTRY_TYPE_FOLDER)) return;
    ::SetWindowTextW(m_ui.Search(), L"");
    ShowPckFiles(entry);
    SetStatusBarInfo(L"Pronto");
}

void TInstDlg::NavigateHistory(int direction) {
    const int next = m_navigationIndex + direction;
    if (pck_isThreadWorking() || next < 0 || next >= static_cast<int>(m_navigationHistory.size())) return;
    m_navigationIndex = next;
    m_replayingHistory = true;
    NavigatePath(m_navigationHistory[next]);
    m_replayingHistory = false;
}

void TInstDlg::NavigateUp() {
    if (!pck_IsValidPck() || pck_isThreadWorking()) return;
    std::wstring path = WithoutTrailingSlash(m_FolderBrowsed);
    const size_t slash = path.find_last_of(L"\\/");
    NavigatePath(slash == std::wstring::npos ? L"" : path.substr(0, slash));
}

void TInstDlg::BrowserSelectionChanged() {
    if (m_updatingBrowser || !pck_IsValidPck()) return;
    const int selected = ListView_GetNextItem(GetDlgItem(IDC_LIST), -1, LVNI_SELECTED);
    if (selected < 0) return;
    const auto entry = GetFileEntryByItem(selected);
    if (!entry || (entry->entryType & PCK_ENTRY_TYPE_DOTDOT)) return;
    m_ui.SetLocation(EntryPath(entry));
}

void TInstDlg::AddBrowserRow(int index, const wchar_t* name, int entryType, uint64_t size, uint64_t compressed, void* rawEntry) {
    const bool parent = (entryType & PCK_ENTRY_TYPE_DOTDOT) != 0;
    const bool folder = (entryType & PCK_ENTRY_TYPE_FOLDER) != 0;
    std::wstring type = parent ? L"Diret\u00f3rio pai" : (folder ? L"Diret\u00f3rio" : L"Arquivo");
    if (!folder) {
        const wchar_t* extension = wcsrchr(name, L'.');
        if (extension && extension[1]) {
            std::wstring suffix = extension + 1;
            std::transform(suffix.begin(), suffix.end(), suffix.begin(), [](wchar_t ch) { return static_cast<wchar_t>(towupper(ch)); });
            type += L" " + suffix;
        }
    }
    const std::wstring actual = parent ? L"" : BrowserText::Size(size);
    const std::wstring packed = parent ? L"" : BrowserText::Size(compressed);
    wchar_t rate[32] = {};
    if (!parent && size) swprintf_s(rate, L"%.1f%%", compressed * 100.0 / size);
    else if (!parent) wcscpy_s(rate, L"\u2014");
    std::wstring path = WithoutTrailingSlash(EntryPath(static_cast<const PCK_UNIFIED_FILE_ENTRY*>(rawEntry)));
    const size_t slash = path.find_last_of(L"\\/");
    path = slash == std::wstring::npos ? L"/" : L"/" + path.substr(0, slash + 1);
    std::replace(path.begin(), path.end(), L'\\', L'/');
    InsertList(GetDlgItem(IDC_LIST), index, LVIF_PARAM | LVIF_IMAGE, folder ? IMGLIST_FOLDER : IMGLIST_FILE,
        rawEntry, 6, name, type.c_str(), actual.c_str(), packed.c_str(), rate, parent ? L"" : path.c_str());
}

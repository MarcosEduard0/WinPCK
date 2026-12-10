//////////////////////////////////////////////////////////////////////
// listViewFunc.cpp: WinPCK interface thread ListView part
// ListView control related operations
//
// This program is written by Li Qiufeng/stsm/liqf
//
// This code is expected to be open source. Please retain the original author information for any modified release based on this code.
//
// 2019.12.25
//////////////////////////////////////////////////////////////////////
#include "tlib.h"
#include "resource.h"
#include "winmain.h"
#include <process.h>
#include <CommCtrl.h>
#include <shlwapi.h>

#define DEBUG_THIS 0
#if !DEBUG_THIS
#include "tDebug.h"
#endif

#define MAX_COLUMN_COUNT		64

#define SORT_FLAG_ASCENDING		0x00010000
#define SORT_FLAG_DESCENDING	0x00020000
//#define SORT_FLAG_SEARCHMODE	0x00040000

#ifdef _USE_CUSTOMDRAW_

#define	HB_GREEN					0
#define	HB_GRAY						1
#define	HB_SELECTED					2
//#define	HB_NOFOCUS					3
#define	HB_COUNT					3

//ListView Colors
#define FILL_COLOR_SELECTED			RGB(218,235,255)
//#define FRAME_COLOR_SELECTED		RGB(000,000,000)
//#define FILL_COLOR_NOFOCUS			RGB(200,240,255)
//#define FRAME_COLOR_NOFOCUS			RGB(100,100,100)
//#define FILL_COLOR_RED				RGB(255,220,220)
//#define FILL_COLOR_YELLOW			RGB(255,255,200)
#define FILL_COLOR_GRAY				RGB(247,250,254)
#define FILL_COLOR_GREEN			RGB(255,255,255)

typedef enum { R_NOTHINGS = 0, R_NORMAL, R_SELECT, R_SEL_NOFOCUS } redrawmode;
redrawmode redraw;
HICON				hIconList[2];
HBRUSH				hBrushs[HB_COUNT];
int					fmtTextAlign[MAX_COLUMN_COUNT];
#endif

DWORD dwSortStatus = SORT_FLAG_ASCENDING;

BOOL TInstDlg::EvNotifyListView(const NMHDR *pNmHdr)
{
	int iCurrentHotItem = ((LPNMLISTVIEW)pNmHdr)->iItem;
	//Debug(L"D ListView:LVN_FIRST %d,all:NM_FIRST-%d\r\n", LVN_FIRST-pNmHdr->code, NM_FIRST - pNmHdr->code);
	switch(pNmHdr->code) {
	case LVN_COLUMNCLICK:
		ProcessColumnClick(((LPNMLISTVIEW)pNmHdr)->hdr.hwndFrom, (LPNMLISTVIEW)pNmHdr, dwSortStatus);
		break;
	case LVN_ITEMCHANGED:
	case NM_CLICK:
		if(-1 != iCurrentHotItem) {
			m_iListHotItem = iCurrentHotItem;
			BrowserSelectionChanged();
#ifdef _DEBUG
			const PCK_UNIFIED_FILE_ENTRY* lpFileEntry = GetFileEntryByItem(iCurrentHotItem);
			DebugA("nFilelenBytes/nNameSizeAnsi = %d\r\n", pck_getFilelenBytesOfEntry(lpFileEntry));
			DebugA("nFilelenLeftBytes/nMaxNameSizeAnsi = %d\r\n", pck_getFilelenLeftBytesOfEntry(lpFileEntry));
#endif
		}
		break;
	case NM_RCLICK:
		if(-1 != iCurrentHotItem) {
			PopupRightMenu(iCurrentHotItem);
		}
		break;
	case NM_DBLCLK:
		if(-1 != iCurrentHotItem) {
			DbClickListView(iCurrentHotItem);
		}
		break;
	case LVN_BEGINDRAG:
		SetCapture();
		SetCursor(m_hCursorAllow);
		m_isSearchWindow = TRUE;
		break;
	case LVN_BEGINLABELEDIT:
		return ListView_BeginLabelEdit(pNmHdr->hwndFrom, ((NMLVDISPINFO*)pNmHdr)->item.lParam);
		break;
	case LVN_ENDLABELEDIT:
		return ListView_EndLabelEdit((NMLVDISPINFO*)pNmHdr);
		break;
	case NM_RETURN:
		break;
	case LVN_KEYDOWN:

		DebugA("D ListView wVKey:%d(%c)\r\n", ((NMLVKEYDOWN*)pNmHdr)->wVKey, ((NMLVKEYDOWN*)pNmHdr)->wVKey);

		BOOL bCtrl = ::GetKeyState(VK_CONTROL) & 0x80;
		//BOOL bShift = ::GetKeyState(VK_SHIFT) & 0x80;  
		BOOL bAlt = ::GetKeyState(VK_MENU) & 0x80; 

		if(bCtrl) {
			switch(((NMLVKEYDOWN*)pNmHdr)->wVKey) {
			//case 'I':
			//	break;
			//case 'W':
			//	break;
			//case 'N':
			//	break;
			//case 'O':
			//	break;
			case 'A':
				SendMessage(WM_COMMAND, ID_MENU_SELECTALL, 0);
				break;
			case 'R':
				SendMessage(WM_COMMAND, ID_MENU_SELECTORP, 0);
				break;
			default:
				break;
			}
		} else if(bAlt) {
			switch(((NMLVKEYDOWN*)pNmHdr)->wVKey) {
			case VK_RETURN:
				SendMessage(WM_COMMAND, MAKELONG(ID_MENU_ATTR, 0), 0);
				break;
			default:
				break;
			}
		} else {
			switch(((NMLVKEYDOWN*)pNmHdr)->wVKey) {
			case VK_BACK:
				DbClickListView(0);
				break;
			case VK_APPS:
				PopupRightMenu(m_iListHotItem);
				break;
			case VK_F2:
				SendMessage(WM_COMMAND, ID_MENU_RENAME, 0);
				break;
			case VK_DELETE:
				SendMessage(WM_COMMAND, ID_MENU_DELETE, 0);
				break;
			default:
				break;
			}
		}

		break;
	}
	return FALSE;
}


void TInstDlg::ListView_Init()
{
	//const LPTSTR	lpszID_LIST[] =	{TEXT("file name"), TEXT("Actual size"), TEXT("Compressed size"), TEXT("Compression ratio")/*, TEXT("Unknown 2")*/};
    const LPTSTR lpszID_LIST[] = { const_cast<LPWSTR>(L"Nome"), const_cast<LPWSTR>(L"Tipo"),
        const_cast<LPWSTR>(L"Tamanho atual"), const_cast<LPWSTR>(L"Tamanho compactado"),
        const_cast<LPWSTR>(L"Taxa"), const_cast<LPWSTR>(L"Caminho interno") };
    const int iID_LIST_cx[] = { 300, 140, 145, 180, 75, 170, -1 };
    const int ifmt[] = { LVCFMT_LEFT, LVCFMT_LEFT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_LEFT };
	InitListView(GetDlgItem(IDC_LIST), lpszID_LIST, iID_LIST_cx, ifmt);

#ifdef _USE_CUSTOMDRAW_
	//The brush used by ListView
	const COLORREF		colorHB[] = { 
		FILL_COLOR_GREEN,
		FILL_COLOR_GRAY,
		FILL_COLOR_SELECTED/*,
		FILL_COLOR_NOFOCUS*/ };

	for(int i = 0;i < HB_COUNT;i++) {
		hBrushs[i] = CreateSolidBrush(colorHB[i]);
	}

	int colCount = sizeof(ifmt) / sizeof(int);

	for(int i = 0;i < colCount;i++) {

		switch(ifmt[i]) {

		case LVCFMT_RIGHT:
			fmtTextAlign[i] = DT_RIGHT;
			break;
		case LVCFMT_CENTER:
			fmtTextAlign[i] = DT_CENTER;
			break;
		case LVCFMT_LEFT:
		default:
			fmtTextAlign[i] = DT_LEFT;
			break;
		}
	}

	//Icons used by ListView
	hIconList[0] = LoadIcon(TApp::GetInstance(), MAKEINTRESOURCE(IDI_ICON_DIR));
	hIconList[1] = LoadIcon(TApp::GetInstance(), MAKEINTRESOURCE(IDI_ICON_FILE));
	//hIconList[2] = LoadIcon(TApp::GetInstance(), MAKEINTRESOURCE(IDI_ICON_FILE));

#endif
}

void TInstDlg::ListView_Uninit()
{
	ImageList_Destroy(m_imageList);
#ifdef _USE_CUSTOMDRAW_
	for(int i = 0; i < HB_COUNT; i++) {
		DeleteObject(hBrushs[i]);
	}

	for(UINT i = 0; i < 2; i++) {
		DestroyIcon(hIconList[i]);
	}

#endif
}

int CALLBACK ListViewCompareProc(LPARAM first, LPARAM second, LPARAM sorting)
{
    const auto a = reinterpret_cast<const PCK_UNIFIED_FILE_ENTRY*>(first);
    const auto b = reinterpret_cast<const PCK_UNIFIED_FILE_ENTRY*>(second);
    if (!a || !b) return 0;
    const bool parentA = (a->entryType & PCK_ENTRY_TYPE_DOTDOT) != 0;
    const bool parentB = (b->entryType & PCK_ENTRY_TYPE_DOTDOT) != 0;
    if (parentA || parentB) return parentA == parentB ? 0 : (parentA ? -1 : 1);
    const bool folderA = (a->entryType & PCK_ENTRY_TYPE_FOLDER) != 0;
    const bool folderB = (b->entryType & PCK_ENTRY_TYPE_FOLDER) != 0;
    if (folderA != folderB) return folderA ? -1 : 1;
    const DWORD state = *reinterpret_cast<DWORD*>(sorting);
    int result = 0;
    auto compare = [](uint64_t x, uint64_t y) { return (x > y) - (x < y); };
    switch (state & 0xffff) {
    case 0: result = _wcsicmp(a->szName, b->szName); break;
    case 1: result = _wcsicmp(PathFindExtensionW(a->szName), PathFindExtensionW(b->szName)); break;
    case 2: result = compare(pck_getFileSizeInEntry(a), pck_getFileSizeInEntry(b)); break;
    case 3: result = compare(pck_getCompressedSizeInEntry(a), pck_getCompressedSizeInEntry(b)); break;
    case 4: {
        const uint64_t sa = pck_getFileSizeInEntry(a), sb = pck_getFileSizeInEntry(b);
        const double ra = sa ? static_cast<double>(pck_getCompressedSizeInEntry(a)) / sa : 0;
        const double rb = sb ? static_cast<double>(pck_getCompressedSizeInEntry(b)) / sb : 0;
        result = (ra > rb) - (ra < rb);
        break;
    }
    case 5: {
        auto parentPath = [](const PCK_UNIFIED_FILE_ENTRY* entry) {
            wchar_t path[MAX_PATH_PCK_260] = {};
            if (entry->entryType == PCK_ENTRY_TYPE_INDEX) wcsncpy_s(path, entry->szName, _TRUNCATE);
            else pck_getNodeRelativePath(path, entry);
            std::wstring text = path;
            while (!text.empty() && (text.back() == L'\\' || text.back() == L'/')) text.pop_back();
            const size_t slash = text.find_last_of(L"\\/");
            return slash == std::wstring::npos ? std::wstring() : text.substr(0, slash);
        };
        result = _wcsicmp(parentPath(a).c_str(), parentPath(b).c_str());
        break;
    }
    }
    return state & SORT_FLAG_ASCENDING ? result : -result;
}

void TInstDlg::ProcessColumnClick(CONST HWND hWndList, CONST NMLISTVIEW * pnmlistview, DWORD& dwSortStatus)
{

	int iLastSort = dwSortStatus & 0xffff;
	int iSortFlag = dwSortStatus & 0xffff0000;

	if(pnmlistview->iSubItem != iLastSort) {
		dwSortStatus = (pnmlistview->iSubItem) | SORT_FLAG_ASCENDING;
	} else {
		if(0 != (SORT_FLAG_ASCENDING & dwSortStatus)) {
			dwSortStatus = (SORT_FLAG_DESCENDING | iLastSort);
		} else {
			dwSortStatus = (SORT_FLAG_ASCENDING | iLastSort);
		}
	}

    ApplyBrowserSort();
}

void TInstDlg::ApplyBrowserSort()
{
    HWND list = GetDlgItem(IDC_LIST);
    ListView_SortItems(list, ListViewCompareProc, reinterpret_cast<LPARAM>(&dwSortStatus));
    HWND header = ListView_GetHeader(list);
    for (int i = 0; i < Header_GetItemCount(header); ++i) {
        HDITEM item = {}; item.mask = HDI_FORMAT;
        Header_GetItem(header, i, &item);
        item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
        if (i == static_cast<int>(dwSortStatus & 0xffff))
            item.fmt |= dwSortStatus & SORT_FLAG_ASCENDING ? HDF_SORTUP : HDF_SORTDOWN;
        Header_SetItem(header, i, &item);
    }
    InvalidateRect(header, nullptr, FALSE);
}

BOOL TInstDlg::ListView_BeginLabelEdit(const HWND hWndList, LPARAM lParam)
{

	if (NULL == lParam)return TRUE;

	const PCK_UNIFIED_FILE_ENTRY* lpFileEntry = (LPPCK_UNIFIED_FILE_ENTRY)lParam;

	size_t nAllowMaxLength;

	if(PCK_ENTRY_TYPE_INDEX == lpFileEntry->entryType) {
		nAllowMaxLength = MAX_PATH_PCK_256;
	} else {
		nAllowMaxLength = pck_getFilelenLeftBytesOfEntry( lpFileEntry) + pck_getFilelenBytesOfEntry(lpFileEntry);

	}

	HWND	hEdit;
	if(NULL == (hEdit = ListView_GetEditControl(hWndList)))return TRUE;
	::SendMessage(hEdit, EM_LIMITTEXT, nAllowMaxLength, 0);

	m_isListviewRenaming = TRUE;

	return FALSE;
}

BOOL TInstDlg::ListView_EndLabelEdit(const NMLVDISPINFO* pNmHdr)
{

	m_isListviewRenaming = FALSE;

	::SetWindowLong(pNmHdr->hdr.hwndFrom, GWL_STYLE, ::GetWindowLong(pNmHdr->hdr.hwndFrom, GWL_STYLE) & (LVS_EDITLABELS ^ 0xffffffff));

	if(NULL != pNmHdr->item.pszText) {
		if(0 == *pNmHdr->item.pszText)return FALSE;

		PCK_UNIFIED_FILE_ENTRY* lpFileEntry = (LPPCK_UNIFIED_FILE_ENTRY)pNmHdr->item.lParam;

		if (0 == wcscmp(lpFileEntry->szName, pNmHdr->item.pszText))
			return FALSE;

		const wchar_t*	lpszInvalid;
		if(PCK_ENTRY_TYPE_INDEX == lpFileEntry->entryType) {
			lpszInvalid = (wchar_t*)TEXT( TEXT_INVALID_PATHCHAR ) + 2;
		} else {
			lpszInvalid = TEXT( TEXT_INVALID_PATHCHAR );
		}

		while(0 != *lpszInvalid) {
			if(NULL != _tcschr(pNmHdr->item.pszText, *lpszInvalid)) {
				TCHAR szPrintf[64];
				_stprintf_s(szPrintf, 64, GetLoadStr(IDS_STRING_INVALIDFILENAME), lpszInvalid);
				MessageBox(szPrintf, TEXT("hint"), MB_OK | MB_ICONASTERISK);
				return FALSE;
			}

			lpszInvalid++;
		}

		if (WINPCK_OK != pck_RenameEntry(lpFileEntry, pNmHdr->item.pszText)) {
				MessageBox(GetLoadStr(IDS_STRING_RENAMEERROR), GetLoadStr(IDS_STRING_ERROR), MB_OK | MB_ICONERROR);
				OpenPckFile(m_Filename, TRUE);
				return FALSE;
		}

		//call modification
		//pck_setMTMemoryUsed(m_PckHandle, 0);
		_beginthread(RenamePckFile, 0, this);

		return TRUE;
	}
	return FALSE;
}

#ifdef _USE_CUSTOMDRAW_
BOOL TInstDlg::EvDrawItemListView(const DRAWITEMSTRUCT* item)
{
    if (item->CtlType != ODT_LISTVIEW || item->itemID == static_cast<UINT>(-1)) return FALSE;
    const bool selected = (item->itemState & ODS_SELECTED) != 0;
    RECT row = item->rcItem;
    const COLORREF color = selected ? UiTheme::Selection :
        (item->itemID & 1 ? UiTheme::Alternate : UiTheme::Panel);
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(item->hDC, &row, brush);
    DeleteObject(brush);
    if (selected) {
        RECT accent = row; accent.right = accent.left + m_ui.Scale(3);
        HBRUSH highlight = CreateSolidBrush(UiTheme::Accent);
        FillRect(item->hDC, &accent, highlight); DeleteObject(highlight);
    }
    const int offset = GetScrollPos(item->hwndItem, SB_HORZ);
    LVITEMW entry = {}; entry.mask = LVIF_IMAGE; entry.iItem = item->itemID;
    ListView_GetItem(item->hwndItem, &entry);
    const int iconSize = m_ui.Scale(16);
    DrawIconEx(item->hDC, -offset + m_ui.Scale(10), row.top + (row.bottom - row.top - iconSize) / 2,
        hIconList[entry.iImage == IMGLIST_FOLDER ? 0 : 1], iconSize, iconSize, 0, nullptr, DI_NORMAL);
    HGDIOBJ old = SelectObject(item->hDC, m_ui.Font());
    SetBkMode(item->hDC, TRANSPARENT);
    int left = -offset;
    for (int column = 0; column < 6; ++column) {
        const int width = ListView_GetColumnWidth(item->hwndItem, column);
        RECT cell = { left + m_ui.Scale(column == 0 ? 34 : 10), row.top,
            left + width - m_ui.Scale(10), row.bottom };
        wchar_t text[1024] = {};
        ListView_GetItemText(item->hwndItem, item->itemID, column, text, 1024);
        SetTextColor(item->hDC, !selected && (column == 1 || column == 5) ? UiTheme::Muted : UiTheme::Text);
        DrawTextW(item->hDC, text, -1, &cell, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS |
            DT_NOPREFIX | (column >= 2 && column <= 4 ? DT_RIGHT : DT_LEFT));
        left += width;
    }
    SelectObject(item->hDC, old);
    return TRUE;
}

#endif
void TInstDlg::InsertList(CONST HWND hWndList, CONST INT iIndex, CONST UINT uiMask, CONST INT iImage, CONST LPVOID lParam, CONST INT nColCount, ...)
{

	if(0 == nColCount)return;

	LVITEMW	item;

	ZeroMemory(&item, sizeof(item));

	va_list	ap;
	va_start(ap, nColCount);

	item.iItem = iIndex;			//Start from 0
	item.iImage = iImage;
	item.iSubItem = 0;
	item.mask = LVIF_TEXT | uiMask;
	item.pszText = va_arg(ap, wchar_t*);
	item.lParam = (LPARAM)lParam;

	//ListView_InsertItem(hWndList,&item);
	::SendMessageW(hWndList, LVM_INSERTITEMW, 0, (LPARAM)&item);

	item.mask = LVIF_TEXT;

	for(item.iSubItem = 1; item.iSubItem < nColCount; item.iSubItem++) {
		//item.iItem = iIndex;			//Start from 0
		//item.iSubItem = i;
		item.pszText = va_arg(ap, wchar_t*);

		//item.pszText = _ultow(i, szID, 10);
		//ListView_SetItem(hWndList,&item);
		::SendMessageW(hWndList, LVM_SETITEMW, 0, (LPARAM)&item);
	}

	va_end(ap);
}

BOOL TInstDlg::InitListView(CONST HWND hWndListView, const LPTSTR *lpszText, const int *icx, const int *ifmt)
{

#ifndef _USE_CUSTOMDRAW_
	HICON hiconItem;     // icon for list-view items 
#endif

	HIMAGELIST hSmall;   // image list for other views 
	LVCOLUMN lvcolumn;

	//full row select
	ListView_SetExtendedListViewStyle(hWndListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	const int *lpicx = icx;
	const int *lpifmt = ifmt;

	lvcolumn.iSubItem = -1;
	while(-1 != *(lpicx)) {
		lvcolumn.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
		lvcolumn.fmt = *(lpifmt++);
		lvcolumn.cx = *(lpicx++);
		lvcolumn.pszText = *(lpszText++);
		lvcolumn.iSubItem++;
		//lvcolumn.iOrder = 0;
		if(ListView_InsertColumn(hWndListView, lvcolumn.iSubItem, &lvcolumn) == -1)
			return FALSE;
	}

#ifdef _USE_CUSTOMDRAW_
	HDC listDc = ::GetDC(hWndListView);
    const int rowHeight = MulDiv(28, GetDeviceCaps(listDc, LOGPIXELSY), 96);
    ::ReleaseDC(hWndListView, listDc);
    hSmall = ImageList_Create(16, rowHeight, ILC_COLOR32, 1, 0);

#else
	hSmall = ImageList_Create(16, 16, ILC_COLOR32, 1, 2);

	hiconItem = LoadIcon(TApp::GetInstance(), MAKEINTRESOURCE(IDI_ICON_DIR));
	ImageList_AddIcon(hSmall, hiconItem);
	DestroyIcon(hiconItem);

	hiconItem = LoadIcon(TApp::GetInstance(), MAKEINTRESOURCE(IDI_ICON_FILE));
	ImageList_AddIcon(hSmall, hiconItem);
	//ImageList_AddIcon(hSmall, hiconItem); 
	DestroyIcon(hiconItem);
#endif
	ListView_SetImageList(hWndListView, hSmall, LVSIL_SMALL);

	return TRUE;
}


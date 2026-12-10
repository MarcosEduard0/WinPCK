//////////////////////////////////////////////////////////////////////
// mainfunc.cpp: WinPCK interface thread part
// Open and display pck files, find files, and record browsing locations
//
// This program is written by Li Qiufeng/stsm/liqf
//
// This code is expected to be open source. Please retain the original author information for any modified release based on this code.
//
// 2012.4.10
// 2012.10.10.OK
//////////////////////////////////////////////////////////////////////

#pragma warning ( disable : 4995 )
#pragma warning ( disable : 4311 )
#pragma warning ( disable : 4005 )

#include "tlib.h"
#include "resource.h"
#include "winmain.h"
#include <shlwapi.h>
#include "OpenSaveDlg.h"
#include <stdio.h>
#include "StopWatch.h"

BOOL TInstDlg::OpenPckFile(const wchar_t *lpszFileToOpen, BOOL isReOpen)
{
    if (GetCurrentThreadId() != GetWindowThreadProcessId(hWnd, nullptr)) {
        UiOpenRequest request = { lpszFileToOpen, isReOpen, FALSE };
        ::SendMessageW(hWnd, UiOpenMessage, 0, reinterpret_cast<LPARAM>(&request));
        return request.result;
    }


	CStopWatch	timer;
	wchar_t	szString[64];
	int		iListTopView;


	if(0 != *lpszFileToOpen && lpszFileToOpen != m_Filename) {
		wcscpy_s(m_Filename, MAX_PATH, lpszFileToOpen);
	}

	if(!isReOpen) {

		*m_FolderBrowsed = 0;
	} else {
		//record location
		iListTopView = ListView_GetTopIndex(GetDlgItem(IDC_LIST));
	}

	const BOOL fileSelected = 0 != *lpszFileToOpen || OpenSingleFile(hWnd, m_Filename, TEXT_FILE_FILTER);
	if (!fileSelected) {
		SetStatusBarInfo(L"Pronto");
		return FALSE;
	}

	if (fileSelected) {
		ResetBrowser();
		timer.start();

		//Convert file name format 
		if(WINPCK_OK == pck_open(m_Filename)) {
			timer.stop();
			swprintf_s(szString, 64, GetLoadStrW(IDS_STRING_OPENOK), timer.getElapsedTime());
			//SetStatusBarText(4, szString);
			SetStatusBarInfo(L"Arquivo lido com sucesso");

			//SetStatusBarText(0, _tcsrchr(m_Filename, TEXT('\\')) + 1);
			SetStatusBarTitle(wcsrchr(m_Filename, L'\\') ? wcsrchr(m_Filename, L'\\') + 1 : m_Filename);
			//SetStatusBarText(3, TEXT(""));
			ClearStatusBarProgress();

			//_stprintf_s(szString, 64, GetLoadStr(IDS_STRING_OPENFILESIZE), pck_filesize());
			//SetStatusBarText(1, szString);
			SetStatusBarFileSize(pck_filesize());

			//_stprintf_s(szString, 64, GetLoadStr(IDS_STRING_OPENFILECOUNT), pck_filecount());
			//SetStatusBarText(2, szString);
			SetStatusBarFileCount(pck_filecount());
			InitializeBrowser();

			if(isReOpen) {
				ShowPckFiles(pck_getFileEntryByPath(m_FolderBrowsed));
				ListView_EnsureVisible(GetDlgItem(IDC_LIST), iListTopView, NULL);
				ListView_EnsureVisible(GetDlgItem(IDC_LIST), iListTopView + ListView_GetCountPerPage(GetDlgItem(IDC_LIST)) - 1, NULL);
			} else
				ShowPckFiles(pck_getRootNode());

			return TRUE;
		} else {
			//SetStatusBarText(4, GetLoadStr(IDS_STRING_PROCESS_ERROR));
			SetStatusBarInfo(GetLoadStrW(IDS_STRING_PROCESS_ERROR));
			pck_close();
			m_ui.Refresh(false, false);
			return FALSE;
		}

	}
	//SetStatusBarText(4, GetLoadStr(IDS_STRING_OPENFAIL));
	SetStatusBarInfo(GetLoadStrW(IDS_STRING_OPENFAIL));
	return FALSE;

}

void ShowFilelistCallback(void* tag, int index, const wchar_t* name, int type, uint64_t size, uint64_t compressed, void* entry)
{
    static_cast<TInstDlg*>(tag)->AddBrowserRow(index, name, type, size, compressed, entry);
}

VOID TInstDlg::SearchPckFiles()
{
	if (!pck_IsValidPck() || pck_isThreadWorking()) return;

	HWND	hList = GetDlgItem(IDC_LIST);

	//Show search text
	wchar_t	szPrintf[512];
	swprintf_s(szPrintf, 512, GetLoadStrW(IDS_STRING_SEARCHING), m_szStrToSearch);
	SetStatusBarInfo(szPrintf);

	m_updatingBrowser = true;
	m_iListHotItem = -1;
	ListView_DeleteAllItems(hList);

	//Clear browsing history
	*m_FolderBrowsed = 0;

	::SendMessage(hList, WM_SETREDRAW, FALSE, 0);

	DWORD dwFoundCount = pck_searchByName(m_szStrToSearch, this, ShowFilelistCallback);

	ApplyBrowserSort();
	::SendMessage(hList, WM_SETREDRAW, TRUE, 0);
	m_updatingBrowser = false;
	m_currentNodeOnShow = pck_getRootNode();
	BrowserLocationChanged(m_currentNodeOnShow);
	InvalidateRect(hList, nullptr, FALSE);

	swprintf_s(szPrintf, 512, GetLoadStrW(IDS_STRING_SEARCHOK), m_szStrToSearch, dwFoundCount > 0 ? dwFoundCount - 1 : 0);
	SetStatusBarInfo(szPrintf);

}

VOID TInstDlg::ShowPckFiles(const PCK_UNIFIED_FILE_ENTRY*	lpNodeToShow)
{
	HWND	hList = GetDlgItem(IDC_LIST);

	if (NULL == lpNodeToShow) {
		MessageBoxW(L"Node Not Found!!!\r\nShow Root Node");
		lpNodeToShow = pck_getRootNode();
	}

	m_currentNodeOnShow = lpNodeToShow;

	m_updatingBrowser = true;
	m_iListHotItem = -1;
	ListView_DeleteAllItems(hList);

	::SendMessage(hList, WM_SETREDRAW, FALSE, 0);

	pck_listByNode(lpNodeToShow, this, ShowFilelistCallback);

	ApplyBrowserSort();
	::SendMessage(hList, WM_SETREDRAW, TRUE, 0);
	m_updatingBrowser = false;
	BrowserLocationChanged(lpNodeToShow);
	InvalidateRect(hList, nullptr, FALSE);

}

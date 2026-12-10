//////////////////////////////////////////////////////////////////////
// mainControlStatus.cpp: WinPCK interface thread part
// Interface control function
//
// This program is written by Li Qiufeng/stsm/liqf
//
// This code is open source. Please retain the original author information for any modified release based on this code.
//
// 2019.9.10
//////////////////////////////////////////////////////////////////////

#include "tlib.h"
#include "resource.h"
//#include "globals.h"
#include "winmain.h"
#include "BrowserText.h"


void TInstDlg::SetStatusBarText(int	iPart, LPCSTR	lpszText)
{
	SendDlgItemMessageA(IDC_STATUS, SB_SETTEXTA, iPart, (LPARAM)lpszText);
	SendDlgItemMessageA(IDC_STATUS, SB_SETTIPTEXTA, iPart, (LPARAM)lpszText);
}

void TInstDlg::SetStatusBarText(int	iPart, LPCWSTR	lpszText)
{
	SendDlgItemMessageW(IDC_STATUS, SB_SETTEXTW, iPart, (LPARAM)lpszText);
	SendDlgItemMessageW(IDC_STATUS, SB_SETTIPTEXTW, iPart, (LPARAM)lpszText);
}

void TInstDlg::SetStatusBarTitle(LPCWSTR lpszText)
{
	SetStatusBarText(0, lpszText);
	m_ui.SetArchiveTitle(lpszText);
}

void TInstDlg::SetStatusBarFileSize(uint64_t size)
{
    std::wstring text = L"Total: " + BrowserText::Number(size) + L" B";
    if (size >= 1024) text += L" (" + BrowserText::Size(size) + L")";
    SetStatusBarText(1, text.c_str());
}

void TInstDlg::SetStatusBarFileCount(uint32_t size)
{
    const std::wstring text = L"Itens: " + BrowserText::Number(size);
    SetStatusBarText(2, text.c_str());
}

void TInstDlg::ClearStatusBarProgress()
{
	SetStatusBarText(3, "");
}

void TInstDlg::SetStatusBarProgress(LPCWSTR lpszText)
{
	SetStatusBarText(3, lpszText);
}

void TInstDlg::SetStatusBarInfo(LPCWSTR lpszText)
{
	SetStatusBarText(4, lpszText);
}
//////////////////////////////////////////////////////////////////////
// globals.h: WinPCK global header file
// Global header file of interface class
//
// This program is written by Li Qiufeng/stsm/liqf
//
// This code is expected to be open source. Please retain the original author information for any modified release based on this code.
//
// 2012.4.10
//////////////////////////////////////////////////////////////////////

#ifndef _GLOBALS_H_
#define _GLOBALS_H_

#include <windows.h>
#include <assert.h>
#include <vector>
using namespace std;

#ifndef UNICODE
#error("please use Unicode charset") 
#endif

//****** some defines *******
#define _USE_CUSTOMDRAW_

#define	THIS_NAME			"WinPCK "
#define	THIS_DESC			L"Explorador de arquivos PCK do Perfect World"
#define	THIS_AUTHOR			L"Autor original: stsm/liqf/Li Qiufeng\r\n" \
							"E-Mail: stsm85@126.com "
#define THIS_UESDLIB        L"Software de c\u00f3digo aberto.\r\n\r\n" \
                            L"Atualiza\u00e7\u00e3o desta vers\u00e3o: Marcos Eduardo\r\n" \
                            L"GitHub: https://github.com/MarcosEduard0\r\n\r\n" \
                            L"Vers\u00e3o anterior: Haly\r\n" \
                            L"https://github.com/halysondev/WinPCK\r\n\r\n" \
                            L"Projeto original: stsm\r\nhttps://github.com/stsm85\r\n\r\n" \
                            L"Bibliotecas de c\u00f3digo aberto\r\n" \
                            "VC LTL(Copyright (C) Chuyu-Team)\r\n" \
                            "libdeflate(Copyright (C) 2016 Eric Biggers)\r\n" \
                            "zlib(Copyright (C) 1995-2011 Mark Adler)\r\n" \
                            "tlib(Copyright (C) 1996-2010 H.Shirouzu) " \
                            

#ifdef _WIN64
	#define	THIS_MAIN_CAPTION	THIS_NAME \
								"64bit v" \
								WINPCK_VERSION
#else
	#define	THIS_MAIN_CAPTION	THIS_NAME \
								"v"WINPCK_VERSION
#endif


//#define	SHELL_LISTVIEW_PARENT_CLASS		TEXT("SHELLDLL_DefView")
#define	SHELL_LISTVIEW_ROOT_CLASS1		TEXT("ExploreWClass")
#define	SHELL_LISTVIEW_ROOT_CLASS2		TEXT("CabinetWClass")
//#define	SHELL_EXENAME					TEXT("\\explorer.exe")

#define	TEXT_INVALID_PATHCHAR			"\\/:*?\"<>|"

#define	TEXT_FILE_FILTER				TEXT(	"PCK compressed file(*.pck;*.zup;*.cup)\0*.pck;*.zup;*.cup\0")	\
										TEXT(	"All files\0*.*\0\0")

#define IMGLIST_FOLDER	0
#define IMGLIST_FILE	1

#define WM_TIMER_PROGRESS_100		(WM_USER + 1)

#define	TIMER_PROGRESS				100

#ifndef SE_CREATE_SYMBOLIC_LINK_NAME
#define SE_CREATE_SYMBOLIC_LINK_NAME  TEXT("SeCreateSymbolicLinkPrivilege")
#endif

#endif

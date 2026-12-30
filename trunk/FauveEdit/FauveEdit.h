// Copyleft 2020 Chris Korda
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or any later version.
/*
        chris korda
 
		revision history:
		rev		date	comments
        00		29apr20	initial version
		01		10jan25	remove needless GDI+ init
		02		30dec26	add command line parser for regression test

*/

// FauveEdit.h : main header file for the FauveEdit application
//
#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"       // main symbols
#include "WinAppCK.h"
#include "LoopTiler.h"
#include "Options.h"

class CMainFrame;
class CFauveTiled;

// CFauveEditApp:
// See FauveEdit.cpp for the implementation of this class
//

class CFauveEditApp : public CWinAppCK
{
public:
	CFauveEditApp();

// Types
	class CFauveLoopTiler : public CLoopTiler {
	public:
		CFauveLoopTiler() { m_pTargetTiler = NULL; }
		virtual	void OnThreadRun(int iThread);
		CFauveTiled	*m_pTargetTiler;
	};

// Attributes
	CMainFrame	*GetMainFrame() const;

// Public data
	COptions	m_options;

// Overrides
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();
	virtual CDocument* OpenDocumentFile(LPCTSTR lpszFileName);
	virtual CDocument* OpenDocumentFile(LPCTSTR lpszFileName, BOOL bAddToMRU);

// Implementation
	UINT  m_nAppLook;
	BOOL  m_bHiColorIcons;
	bool	m_bIsOpeningDoc;
	bool	m_bDragPreview;
	CFauveLoopTiler	m_LoopTiler;

// Overrides
	virtual void PreLoadState();
	virtual void LoadCustomState();
	virtual void SaveCustomState();

// Message map
protected:
	DECLARE_MESSAGE_MAP()
	afx_msg void OnAppAbout();
};

extern CFauveEditApp theApp;

inline CMainFrame* CFauveEditApp::GetMainFrame() const
{
	return reinterpret_cast<CMainFrame*>(m_pMainWnd);
}

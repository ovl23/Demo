#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <queue>

using namespace std;

class SearchHelper;
string GetKeyboardInput();

// We pass pointer to this structure to each searching thread
struct SEARCH_STRUCT
{
	// Pointer to the main class
	SearchHelper*	m_pHelper;
	// Template for search
	wstring			m_wsSearchString;
	// Handle to itself
	HANDLE			m_hThread;

	SEARCH_STRUCT(SearchHelper *pHelper, wstring wsSearchString) : m_pHelper(pHelper), 
		m_hThread(NULL), m_wsSearchString(wsSearchString) { ; }
};

class SearchHelper
{
	// Root folder to search
	wstring m_wszRootPath;
	// Singleton simulation
	bool m_bStarted;
	// Structures to pass to search threads
	vector<SEARCH_STRUCT> m_vSearchers;
	// Buffer with found strings
	queue<wstring> m_qPrintBuffers;
	// Simple thread synchronization
	CRITICAL_SECTION m_csPrintBuffersLocker;
	// Event to be sent to threads in case of "exit" typed by user
	HANDLE m_hStopEvent;
	// Handle to the printing thread
	HANDLE m_hPrintThread;

	void LockPrintBuffers() { EnterCriticalSection(&m_csPrintBuffersLocker); }
	void UnlockPrintBuffers() { LeaveCriticalSection(&m_csPrintBuffersLocker); }

public:
	SearchHelper(wstring root);
	virtual ~SearchHelper();

	bool StartScan();
	void StopScan();
	void AddStringToBuffers(const wstring& substr, const wstring& filename);
	void PrintBuffers();

	void AddSearcher(wstring substring);
	wstring GetRootPath() { return m_wszRootPath; }
	HANDLE GetStopEvent() { return m_hStopEvent; }
};

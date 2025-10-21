#include "SearchHelper.h"
#include <tchar.h>
#include <stdio.h>

/*
    Gets up to (iBufLen - 1) symbols
    stops on \n entered
*/
string GetKeyboardInput()
{
    const int iBufLen = 10;
    char szBuffer[iBufLen] = { 0 }, c;
    for (int i = 0; i < iBufLen - 1; i++)
    {
        c = getchar();
        if (c == '\n')
            break;
        szBuffer[i] = c;
    }
    return string(szBuffer);
}

/*
*   Searching in wsRoot folder for pSearchStruct->m_wsSearchString in file names
*   Adds found filename by calling pSearchStruct->m_pHelper->AddStringToBuffers function
*   For subfolders calls itself recurrently
*/
void SearchFunction(SEARCH_STRUCT* pSearchStruct, wstring& wsRoot)
{
    if (pSearchStruct == NULL || pSearchStruct->m_pHelper == NULL)
        return;
    
    wstring& wsSubStr = pSearchStruct->m_wsSearchString;
    wstring search_path = wsRoot + wstring(L"\\*.*");

    WIN32_FIND_DATA fd;
    HANDLE hFind = FindFirstFile(search_path.c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (WaitForSingleObject(pSearchStruct->m_pHelper->GetStopEvent(), 10) == WAIT_OBJECT_0)
                break;

            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                // Case sensitive search
                bool bFound = wcsstr(fd.cFileName, wsSubStr.c_str());
                if (bFound)
                {
                    // AddStringToBuffers should be thread-safe
                    pSearchStruct->m_pHelper->AddStringToBuffers(wsSubStr, wstring(fd.cFileName));
                }
            }
            else
            {
                if (wcscmp(fd.cFileName, L".") != 0 && wcscmp(fd.cFileName, L"..") != 0)
                {
                    // Call itself for subfolders
                    wstring folder2 = wsRoot;
                    folder2 += L"\\";
                    folder2 += fd.cFileName;
                    SearchFunction(pSearchStruct, folder2);
                }
            }
        } while (::FindNextFile(hFind, &fd));
        ::FindClose(hFind);
    }
}

// Thread Function for search
DWORD WINAPI SearchingThreadFunction(void* arg)
{
    if (!arg)
        return (DWORD)-1;

    SEARCH_STRUCT* pSearchStruct = (SEARCH_STRUCT*)arg;

    if(pSearchStruct->m_pHelper == NULL)
        return (DWORD)-2;

    wstring wsRoot = pSearchStruct->m_pHelper->GetRootPath();
    SearchFunction(pSearchStruct, wsRoot);

    return 0;
}

// Thread Function for printing
DWORD WINAPI PrintingThreadFunction(void* arg)
{
    if (!arg)
        return (DWORD)-1;

    SearchHelper* pHelper = (SearchHelper*)arg;
    const int iSleepTimeout = 10; // ms
    const int iCountMax = 500; // Till next buffer print
    int iCounter = 0;

    while (true)
    {
        if (WaitForSingleObject(pHelper->GetStopEvent(), iSleepTimeout) == WAIT_OBJECT_0)
            break;

        if (iCounter++ >= iCountMax)
        {
            iCounter = 0;
            pHelper->PrintBuffers();
        }
    };

    return 0;
}


SearchHelper::SearchHelper(wstring root) : m_wszRootPath(root), m_bStarted(false), m_hPrintThread(NULL)
{
    InitializeCriticalSection(&m_csPrintBuffersLocker);
    m_hStopEvent = CreateEvent(NULL, TRUE, FALSE, L"STOP_PRINTING");
    if(m_hStopEvent == NULL)
        wprintf(L" Cannot create printing event!\n");
}

SearchHelper::~SearchHelper()
{
    for (auto elem : m_vSearchers)
    {
       HANDLE& hThread = elem.m_hThread;
       if (hThread != NULL)
       {
           CloseHandle(hThread);
           hThread = NULL;
       }
    }

    DeleteCriticalSection(&m_csPrintBuffersLocker);

    if(m_hStopEvent != NULL)
        CloseHandle(m_hStopEvent);

    if (m_hPrintThread != NULL)
        CloseHandle(m_hPrintThread);
}

void SearchHelper::PrintBuffers()
{
#ifdef _DEBUG
    static int iCounter = 0;
    wprintf(L"\n Printing %d time.\n", ++iCounter);
#endif

    LockPrintBuffers();
    while (m_qPrintBuffers.size() > 0)
    {
        wprintf(m_qPrintBuffers.front().c_str());
		m_qPrintBuffers.pop();
    }
    UnlockPrintBuffers();
}

bool SearchHelper::StartScan()
{
    // Only one scan allowed
    if (m_bStarted)
        return false;
    if (m_vSearchers.size() == 0)
        return false;

    for(int i = 0; i < m_vSearchers.size(); i++)
    {
        SEARCH_STRUCT* ptr = &(m_vSearchers[i]);
        HANDLE hThread = CreateThread(NULL, 0, SearchingThreadFunction, (void*)ptr, 0, NULL);
        if (hThread == NULL)
        {
            wprintf(L" Cannot create scanning thread!\n");
            return false;
        }
        else
            ptr->m_hThread = hThread;
    }

    m_hPrintThread =  CreateThread(NULL, 0, PrintingThreadFunction, (void*)this, 0, NULL);
    if (m_hPrintThread == NULL)
    {
        wprintf(L" Cannot create printing thread!\n");
        return false;
    }

    m_bStarted = true;
    return true;
}

void SearchHelper::StopScan()
{
    if (!m_bStarted)
        return;

    if(m_hStopEvent)
        SetEvent(m_hStopEvent);

    for (auto elem : m_vSearchers)
    {
        if (elem.m_hThread)
        {
            // It could be INFINITE here
            WaitForSingleObject(elem.m_hThread, 10000);
        }
    }

    if (m_hPrintThread != NULL)
        WaitForSingleObject(m_hPrintThread, 10000);
}

void SearchHelper::AddSearcher(wstring substring)
{
    SEARCH_STRUCT searcher(this, substring);
    m_vSearchers.push_back(searcher);
}

void SearchHelper::AddStringToBuffers(const wstring& substr, const wstring& filename)
{
    wstring str = L" Search substring: [";
    str += substr;
    str += L"], file name = [";
    str += filename;
    str += L"]\n";
    LockPrintBuffers();
    m_qPrintBuffers.push(str);
    UnlockPrintBuffers();
}


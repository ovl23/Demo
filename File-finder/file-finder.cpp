// file-finder.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <string>
#include "SearchHelper.h"

/*
    Program "file-finder" written by Oleg Lyamtsev as an interview exercise.
    It works on Windows and searches CaSe SenSItive substrings 
    in Unicode file names (including extensions)
    This function stops only when user inputs "exit\n" in console
*/
int _tmain(int argc, TCHAR* argv[])
{
    wprintf(L" Program \"File finder\" written by Oleg Lyamtsev.\n");

    if (argc < 3)
    {
        wprintf(L" Usage: file-finder <dir> <substring1> [<substring2> [<substring3>]...]\n");
        return 0;
    }

    SearchHelper helper(argv[1]);
    for (int i = 2; i < argc; i++)
    {
        helper.AddSearcher(argv[i]);
    }

    if (!helper.StartScan())
    {
        wprintf(L" Cannot start scan!\n");
        return -1;
    }

    while (true)
    {
        string szInput = GetKeyboardInput();
        if (szInput == string("dump"))
        {
            helper.PrintBuffers();
        }
        else
            if (szInput == string("exit"))
            {
                helper.StopScan();
                helper.PrintBuffers();
                break;
            }
    };

    return 0;
}

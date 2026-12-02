// embedded.cpp — reads the files embedded in the .exe with the Windows resource API.
//
// This file includes <windows.h> but NOT raylib.h: both define functions with the same
// names (DrawText, CloseWindow, ShowCursor...), so they must live in separate files.
#include "embedded.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

bool getEmbeddedMusic(const unsigned char** data, int* size) {
    // RT_RCDATA = "raw data" resource; "MUSIC_MP3" is the name given in resources.rc
    HRSRC res = FindResourceA(nullptr, "MUSIC_MP3", MAKEINTRESOURCEA(10));
    if (!res) return false;
    HGLOBAL handle = LoadResource(nullptr, res);
    if (!handle) return false;
    // The resource stays in memory for as long as the program runs
    *data = static_cast<const unsigned char*>(LockResource(handle));
    *size = (int)SizeofResource(nullptr, res);
    return *data != nullptr && *size > 0;
}

#else
bool getEmbeddedMusic(const unsigned char**, int*) { return false; }
#endif

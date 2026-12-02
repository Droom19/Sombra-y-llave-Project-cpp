// embedded.h — access to files embedded inside the .exe (see resources.rc).
#pragma once

// Gives the embedded music (MP3 bytes). Returns false if it isn't available
// (for example, when building on a system other than Windows).
bool getEmbeddedMusic(const unsigned char** data, int* size);

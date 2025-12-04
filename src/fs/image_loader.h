#ifndef _IMAGE_LOADER_H_
#define _IMAGE_LOADER_H_

#include <circle/types.h>

// Loads an image from file into a buffer
// Supported formats:
// - .rgba (Raw 800x480x4 bytes)
// - .bmp (24-bit or 32-bit, scaled to 800x480 if possible or just loaded)
// Returns true on success.
// pBuffer must be allocated by caller (800*480*4 bytes).
bool LoadImage(const char *pPath, u32 *pBuffer, unsigned width, unsigned height);

#endif

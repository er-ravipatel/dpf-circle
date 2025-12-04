#ifndef _OSD_H_
#define _OSD_H_

#include <circle/types.h>

// Draws a single character (8x8) to the buffer
void DrawChar(int x, int y, char c, u32 color, u32 *pBuffer, unsigned width);

#endif

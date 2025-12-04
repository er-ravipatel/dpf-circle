#include "image_loader.h"
#include "fs_manager.h"
#include "../platform/logger.h"
#include <circle/util.h>
#include <circle/fs/fatfs/file.h>
#include <circle/alloc.h>

// Configure stb_image
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO // We will read file to memory first
// #define STBI_ONLY_JPEG // Enabled all formats
// #define STBI_ONLY_PNG
// #define STBI_ONLY_BMP
#define STBI_NO_LINEAR
#define STBI_NO_HDR
// Map malloc/free to Circle's new/delete or standard malloc if available
// Circle usually provides malloc/free in lib/stdlib if linked, or we can use new/delete.
// Safe bet is to use standard malloc/free if Circle's stdlib is used (which it is by default in recent versions).
// If not, we'd need custom wrappers. We'll assume standard malloc works.
#include "stb_image.h"

// Helper to check extension
static bool EndsWith(const char *str, const char *suffix)
{
    if (!str || !suffix) return false;
    unsigned lenStr = strlen(str);
    unsigned lenSuffix = strlen(suffix);
    if (lenSuffix > lenStr) return false;
    return strcasecmp(str + lenStr - lenSuffix, suffix) == 0;
}

bool LoadImage(const char *pPath, u32 *pBuffer, unsigned width, unsigned height)
{
    LOG_INFO("Loading image: %s", pPath);
    
    CFile file;
    if (file.Open(pPath, CFile::ReadOnly) != 0) {
        LOG_ERROR("Failed to open image: %s", pPath);
        return false;
    }

    // 1. Raw RGBA (Fast path)
    if (EndsWith(pPath, ".rgba")) {
        unsigned expectedSize = width * height * 4;
        unsigned read = file.Read(pBuffer, expectedSize);
        file.Close();
        if (read != expectedSize) {
            LOG_WARN("RGBA file size mismatch. Read %u, expected %u", read, expectedSize);
            return false;
        }
        return true;
    }

    // 2. Use stb_image for JPG, PNG, BMP
    // Read entire file to memory
    unsigned fileSize = file.Size();
    if (fileSize == 0) {
        file.Close();
        return false;
    }

    u8 *pFileBuf = new u8[fileSize];
    if (file.Read(pFileBuf, fileSize) != fileSize) {
        delete[] pFileBuf;
        file.Close();
        return false;
    }
    file.Close();

    int w, h, channels;
    // Force 4 channels (RGBA)
    stbi_convert_iphone_png_to_rgb(1); // Handle iPhone proprietary PNGs
    u8 *pImgData = stbi_load_from_memory(pFileBuf, fileSize, &w, &h, &channels, 4);
    delete[] pFileBuf;

    if (!pImgData) {
        LOG_ERROR("stb_image failed to load %s", pPath);
        return false;
    }

    // Scale/Crop to fit 800x480 (pBuffer)
    // For simplicity, we just resize using nearest neighbor or copy top-left.
    // Ideally we'd use stb_image_resize, but that's another header.
    // We'll do a simple nearest neighbor scale to fill the screen.
    
    // Clear buffer first
    memset(pBuffer, 0, width * height * 4);

    // Simple scaling loop
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < width; ++x) {
            // Map dest (x,y) to src (sx, sy)
            int sx = (x * w) / width;
            int sy = (y * h) / height;
            
            const u8 *pSrcPixel = pImgData + (sy * w + sx) * 4;
            
            // stbi outputs R G B A
            u8 r = pSrcPixel[0];
            u8 g = pSrcPixel[1];
            u8 b = pSrcPixel[2];
            u8 a = pSrcPixel[3];
            
            // Circle framebuffer (32-bit) is usually BGRA or RGBA.
            // If we assume standard 32-bit:
            // pBuffer[y * width + x] = (a << 24) | (b << 16) | (g << 8) | r;
            // Note: If colors are swapped, swap r/b here.
            pBuffer[y * width + x] = (a << 24) | (b << 16) | (g << 8) | r;
        }
    }

    stbi_image_free(pImgData);
    return true;
}

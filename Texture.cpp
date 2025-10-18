#include "Texture.h"
#include <windows.h>
#include <gdiplus.h>
#include <iostream>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// GDI+ initialization
static ULONG_PTR gdiToken = 0;

struct GdiInit {
    GdiInit() {
        GdiplusStartupInput input;
        GdiplusStartup(&gdiToken, &input, NULL);
    }
    ~GdiInit() {
        if (gdiToken) GdiplusShutdown(gdiToken);
    }
};

static GdiInit _gdiInit;

// Global atlas instance
TextureAtlas* gAtlas = nullptr;

bool TextureAtlas::loadFromFile(const std::string& filepath) {
    // Convert to wide string
    int wlen = MultiByteToWideChar(CP_UTF8, 0, filepath.c_str(), -1, NULL, 0);
    if (wlen == 0) {
        std::cerr << "Failed to convert path to wide string: " << filepath << std::endl;
        return false;
    }
    
    std::wstring wpath(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, filepath.c_str(), -1, &wpath[0], wlen);
    
    // Load with GDI+
    Bitmap* bitmap = Bitmap::FromFile(wpath.c_str());
    if (!bitmap || bitmap->GetLastStatus() != Ok) {
        std::cerr << "Failed to load texture: " << filepath << std::endl;
        if (bitmap) delete bitmap;
        return false;
    }
    
    width = bitmap->GetWidth();
    height = bitmap->GetHeight();
    
    // Calculate tiles
    tilesPerRow = width / tileSize;
    tilesPerColumn = height / tileSize;
    
    std::cout << "Loading texture atlas: " << filepath << std::endl;
    std::cout << "  Size: " << width << "x" << height << std::endl;
    std::cout << "  Tile size: " << tileSize << "x" << tileSize << std::endl;
    std::cout << "  Grid: " << tilesPerRow << "x" << tilesPerColumn << " tiles" << std::endl;
    
    // Lock bitmap for reading
    Rect rect(0, 0, width, height);
    BitmapData data;
    if (bitmap->LockBits(&rect, ImageLockModeRead, PixelFormat32bppARGB, &data) != Ok) {
        std::cerr << "Failed to lock bitmap bits" << std::endl;
        delete bitmap;
        return false;
    }
    
    // Create OpenGL texture
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    // Upload to GPU (GDI+ uses BGRA format)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, data.Scan0);
    
    // Set texture parameters for pixel-perfect rendering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    bitmap->UnlockBits(&data);
    delete bitmap;
    
    std::cout << "Texture atlas loaded successfully!" << std::endl;
    return true;
}
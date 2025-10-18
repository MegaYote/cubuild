#ifndef TEXTURE_H
#define TEXTURE_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <iostream>

// Forward declare Windows/GDI+ types to avoid including windows.h in header
namespace Gdiplus {
    class Bitmap;
}

class TextureAtlas {
public:
    GLuint textureID;
    int width;
    int height;
    int tileSize;
    int tilesPerRow;
    int tilesPerColumn;
    
    TextureAtlas() : textureID(0), width(0), height(0), tileSize(16), tilesPerRow(0), tilesPerColumn(0) {}
    
    ~TextureAtlas() {
        cleanup();
    }
    
    // Load texture atlas from file
    bool loadFromFile(const std::string& filepath);
    
    // Get UV coordinates for a tile at (col, row) where (0,0) is top-left
    // Returns vec4(u_min, v_min, u_max, v_max)
    glm::vec4 getTileUV(int col, int row) const {
        if (width == 0 || height == 0 || tileSize == 0) {
            return glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);
        }

        // No padding - pure pixel-perfect UVs like Minecraft Alpha
        float pixelU = 1.0f / (float)width;
        float pixelV = 1.0f / (float)height;

        float u_min = (float)(col * tileSize) * pixelU;
        float v_min = (float)(row * tileSize) * pixelV;
        float u_max = (float)((col + 1) * tileSize) * pixelU;
        float v_max = (float)((row + 1) * tileSize) * pixelV;

        return glm::vec4(u_min, v_min, u_max, v_max);
    }
    
    // Get UV coordinates for a tile by index (row-major order)
    glm::vec4 getTileUVByIndex(int index) const {
        if (tilesPerRow == 0) return glm::vec4(0.0f);
        int col = index % tilesPerRow;
        int row = index / tilesPerRow;
        return getTileUV(col, row);
    }
    
    bool isValid() const {
        return textureID != 0 && width > 0 && height > 0;
    }
    
    void cleanup() {
        if (textureID != 0) {
            glDeleteTextures(1, &textureID);
            textureID = 0;
        }
    }
};

// Global texture atlas instance
extern TextureAtlas* gAtlas;

#endif
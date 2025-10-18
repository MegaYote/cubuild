#ifndef HOTBAR_H
#define HOTBAR_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Block.h"
#include "Texture.h"
#include "Shader.h"
#include <vector>
#include <string>
#include <iostream>
#include <map>
#include <windows.h>
#include <gdiplus.h>




class Hotbar {
public:
    static constexpr int SLOT_COUNT = 9;
    static constexpr int ICON_SIZE = 64; // Resolution of 3D icon texture
    
    // Hotbar state
    BlockType slots[SLOT_COUNT];
    int selectedSlot;
    
    // UI textures
    GLuint hotbarTexture;
    GLuint hotbarHighlightTexture;
    int hotbarWidth, hotbarHeight;
    int highlightWidth, highlightHeight;
    
    // 3D block icon textures (one per block type)
    std::map<BlockType, GLuint> blockIconTextures;
    GLuint iconFBO; // Framebuffer for rendering 3D blocks
    GLuint iconDepthBuffer;
    
    // Screen dimensions (needed for positioning)
    int screenWidth, screenHeight;
    
    Hotbar(int screenW, int screenH) 
        : selectedSlot(0), 
          hotbarTexture(0), 
          hotbarHighlightTexture(0),
          hotbarWidth(0), 
          hotbarHeight(0),
          highlightWidth(0),
          highlightHeight(0),
          iconFBO(0),
          iconDepthBuffer(0),
          screenWidth(screenW),
          screenHeight(screenH) {
        
        // Initialize slots with different block types
        slots[0] = BlockType::GRASS;
        slots[1] = BlockType::DIRT;
        slots[2] = BlockType::STONE;
        slots[3] = BlockType::SAND;
        slots[4] = BlockType::GRASS;
        slots[5] = BlockType::DIRT;
        slots[6] = BlockType::STONE;
        slots[7] = BlockType::SAND;
        slots[8] = BlockType::GRASS;
    }
    
    bool loadTextures(const std::string& hotbarPath, const std::string& highlightPath) {
    // Load hotbar background using GDI+ directly
    hotbarTexture = loadTextureFromFile(hotbarPath, hotbarWidth, hotbarHeight);
    if (hotbarTexture == 0) {
        std::cerr << "Failed to load hotbar texture from: " << hotbarPath << std::endl;
        return false;
    }
    std::cout << "Loaded hotbar texture: " << hotbarWidth << "x" << hotbarHeight << std::endl;
    
    // Load highlight texture
    hotbarHighlightTexture = loadTextureFromFile(highlightPath, highlightWidth, highlightHeight);
    if (hotbarHighlightTexture == 0) {
        std::cerr << "Failed to load highlight texture from: " << highlightPath << std::endl;
        return false;
    }
    std::cout << "Loaded highlight texture: " << highlightWidth << "x" << highlightHeight << std::endl;
    
    return true;
}

private:
// Helper function to load a texture from file
GLuint loadTextureFromFile(const std::string& filepath, int& outWidth, int& outHeight) {
    // Convert to wide string
    int wlen = MultiByteToWideChar(CP_UTF8, 0, filepath.c_str(), -1, NULL, 0);
    if (wlen == 0) return 0;
    
    std::wstring wpath(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, filepath.c_str(), -1, &wpath[0], wlen);
    
    // Load with GDI+
    Gdiplus::Bitmap* bitmap = Gdiplus::Bitmap::FromFile(wpath.c_str());
    if (!bitmap || bitmap->GetLastStatus() != Gdiplus::Ok) {
        if (bitmap) delete bitmap;
        return 0;
    }
    
    outWidth = bitmap->GetWidth();
    outHeight = bitmap->GetHeight();
    
    // Lock bitmap
    Gdiplus::Rect rect(0, 0, outWidth, outHeight);
    Gdiplus::BitmapData data;
    if (bitmap->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        delete bitmap;
        return 0;
    }
    
    // Create OpenGL texture
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, outWidth, outHeight, 0, GL_BGRA, GL_UNSIGNED_BYTE, data.Scan0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);  // Changed from GL_LINEAR
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);  // Changed from GL_LINEAR
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    bitmap->UnlockBits(&data);
    delete bitmap;

    return texID;
}

public:
    
    void generate3DBlockIcons(Shader& shader) {
        // Save current viewport to restore after icon generation
        GLint prevViewport[4];
        glGetIntegerv(GL_VIEWPORT, prevViewport);
        
        // Create framebuffer for rendering 3D block icons
        glGenFramebuffers(1, &iconFBO);
        glGenRenderbuffers(1, &iconDepthBuffer);
        
        // Setup depth buffer
        glBindRenderbuffer(GL_RENDERBUFFER, iconDepthBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, ICON_SIZE, ICON_SIZE);
        
        // Generate icon for each unique block type
        BlockType blockTypes[] = {BlockType::GRASS, BlockType::DIRT, BlockType::STONE, BlockType::SAND};
        
        for (BlockType type : blockTypes) {
            GLuint iconTexture;
            glGenTextures(1, &iconTexture);
            glBindTexture(GL_TEXTURE_2D, iconTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ICON_SIZE, ICON_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            
            // Attach texture to framebuffer
            glBindFramebuffer(GL_FRAMEBUFFER, iconFBO);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, iconTexture, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, iconDepthBuffer);
            
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "Framebuffer not complete for block icon!" << std::endl;
                continue;
            }
            
            // Bind atlas texture
        if (gAtlas && gAtlas->textureID != 0) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gAtlas->textureID);
            shader.setInt("texAtlas", 0);
        }
            
            // Store the texture
            blockIconTextures[type] = iconTexture;
        }
        
        // Restore default framebuffer and viewport
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
        
        std::cout << "Generated " << blockIconTextures.size() << " 3D block icons" << std::endl;
    }
    
    void render3DBlockToTexture(BlockType type, Shader& shader) {
        // Setup viewport for icon rendering
        glViewport(0, 0, ICON_SIZE, ICON_SIZE);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f); // Transparent background
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        
        shader.use();
        
        // Setup isometric-style camera for nice 3D look
        glm::mat4 projection = glm::perspective(glm::radians(30.0f), 1.0f, 0.1f, 10.0f);
        glm::vec3 cameraPos = glm::vec3(2.0f, 2.5f, 2.0f);
        glm::vec3 blockCenter = glm::vec3(0.5f, 0.5f, 0.5f);
        glm::mat4 view = glm::lookAt(cameraPos, blockCenter, glm::vec3(0.0f, 1.0f, 0.0f));
        
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        
        // Bind atlas texture
        if (gAtlas && gAtlas->textureID != 0) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gAtlas->textureID);
            shader.setInt("texAtlas", 0);
        }
        
        // Create a single cube mesh for this block
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        createBlockMesh(type, vertices, indices);
        
        // Upload to GPU
        GLuint VAO, VBO, EBO;
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        
        // Vertex attributes (same as chunk rendering)
        const GLsizei STRIDE = 12 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, STRIDE, (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, STRIDE, (void*)(8 * sizeof(float)));
        glEnableVertexAttribArray(3);
        
        // Render the block
        glm::mat4 model = glm::mat4(1.0f);
        shader.setMat4("model", model);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        
        // Cleanup
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
    
    void createBlockMesh(BlockType type, std::vector<float>& vertices, std::vector<unsigned int>& indices) {
        glm::vec3 color(1.0f, 1.0f, 1.0f);
        Block block(type);

        // Get tile coordinates for each face
        int topCol, topRow, bottomCol, bottomRow;
        int rightCol, rightRow, leftCol, leftRow;
        int frontCol, frontRow, backCol, backRow;

        block.getTileCoords(0, topCol, topRow);
        block.getTileCoords(1, bottomCol, bottomRow);
        block.getTileCoords(2, rightCol, rightRow);
        block.getTileCoords(3, leftCol, leftRow);
        block.getTileCoords(4, frontCol, frontRow);
        block.getTileCoords(5, backCol, backRow);

        // Add all 6 faces with appropriate lighting
        addCubeFace(vertices, indices, 0, topCol, topRow, color * 1.0f);        // Top (full bright)
        addCubeFace(vertices, indices, 1, bottomCol, bottomRow, color * 0.5f);  // Bottom (dark)
        addCubeFace(vertices, indices, 2, rightCol, rightRow, color * 0.85f);   // Right
        addCubeFace(vertices, indices, 3, leftCol, leftRow, color * 0.85f);     // Left
        addCubeFace(vertices, indices, 4, frontCol, frontRow, color * 0.92f);   // Front
        addCubeFace(vertices, indices, 5, backCol, backRow, color * 0.92f);     // Back
    }
    
    void addCubeFace(std::vector<float>& vertices, std::vector<unsigned int>& indices, 
                 int face, int tileCol, int tileRow, glm::vec3 color) {
    unsigned int startIndex = vertices.size() / 12;
    glm::vec3 v[4];
    
    // Define cube face vertices
    switch(face) {
        case 0: // Top
            v[0] = glm::vec3(0, 1, 1); v[1] = glm::vec3(1, 1, 1);
            v[2] = glm::vec3(1, 1, 0); v[3] = glm::vec3(0, 1, 0);
            break;
        case 1: // Bottom
            v[0] = glm::vec3(0, 0, 0); v[1] = glm::vec3(1, 0, 0);
            v[2] = glm::vec3(1, 0, 1); v[3] = glm::vec3(0, 0, 1);
            break;
        case 2: // Right (+X)
            v[0] = glm::vec3(1, 0, 1); v[1] = glm::vec3(1, 0, 0);
            v[2] = glm::vec3(1, 1, 0); v[3] = glm::vec3(1, 1, 1);
            break;
        case 3: // Left (-X)
            v[0] = glm::vec3(0, 0, 0); v[1] = glm::vec3(0, 0, 1);
            v[2] = glm::vec3(0, 1, 1); v[3] = glm::vec3(0, 1, 0);
            break;
        case 4: // Front (+Z)
            v[0] = glm::vec3(0, 0, 1); v[1] = glm::vec3(1, 0, 1);
            v[2] = glm::vec3(1, 1, 1); v[3] = glm::vec3(0, 1, 1);
            break;
        case 5: // Back (-Z)
            v[0] = glm::vec3(1, 0, 0); v[1] = glm::vec3(0, 0, 0);
            v[2] = glm::vec3(0, 1, 0); v[3] = glm::vec3(1, 1, 0);
            break;
    }
    
    // Get UV coordinates from atlas
    glm::vec4 uvRect(0, 0, 1, 1);
    if (gAtlas && gAtlas->isValid()) {
        uvRect = gAtlas->getTileUV(tileCol, tileRow);
    }
    
    // Direct UV mapping for hotbar icons (no tiling)
    glm::vec2 uvCorners[4] = {
        glm::vec2(uvRect.x, uvRect.w),   // Bottom-left
        glm::vec2(uvRect.z, uvRect.w),   // Bottom-right
        glm::vec2(uvRect.z, uvRect.y),   // Top-right
        glm::vec2(uvRect.x, uvRect.y)    // Top-left
    };
    
    // Add vertices
    for (int i = 0; i < 4; i++) {
        // Position
        vertices.push_back(v[i].x);
        vertices.push_back(v[i].y);
        vertices.push_back(v[i].z);
        
        // Color (white)
        vertices.push_back(1.0f);
        vertices.push_back(1.0f);
        vertices.push_back(1.0f);
        
        // Direct UVs (not used for direct mode)
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);
        
        // tileRect with negative marker for direct mode
        vertices.push_back(uvCorners[i].x);
        vertices.push_back(uvCorners[i].y);
        vertices.push_back(-1.0f);  // Marker for direct UV mode
        vertices.push_back(0.0f);
    }
    
    // Indices
    indices.push_back(startIndex + 0);
    indices.push_back(startIndex + 1);
    indices.push_back(startIndex + 2);
    indices.push_back(startIndex + 2);
    indices.push_back(startIndex + 3);
    indices.push_back(startIndex + 0);
}
    
    void selectSlot(int slot) {
        if (slot >= 0 && slot < SLOT_COUNT) {
            selectedSlot = slot;
        }
    }
    
    BlockType getSelectedBlock() const {
        return slots[selectedSlot];
    }
    
    void render() {
        if (hotbarTexture == 0) return;
        
        // Save OpenGL state - CRITICAL: Save viewport FIRST before any changes
        GLint prevViewport[4];
        glGetIntegerv(GL_VIEWPORT, prevViewport);
        GLint prevProgram = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
        
        glUseProgram(0);
        // Don't change viewport here - we're rendering in 2D overlay on the full screen
        
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);
        
        // Setup orthographic projection for 2D rendering
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0, screenWidth, screenHeight, 0, -1, 1);
        
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        
        // Calculate hotbar position (centered at bottom)
        float scale = 3.0f;
        float drawWidth = hotbarWidth * scale;
        float drawHeight = hotbarHeight * scale;
        float x = (screenWidth - drawWidth) / 2.0f;
        float y = screenHeight - drawHeight - 20.0f;
        
        // Draw hotbar background
        glBindTexture(GL_TEXTURE_2D, hotbarTexture);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(x, y);
            glTexCoord2f(1, 0); glVertex2f(x + drawWidth, y);
            glTexCoord2f(1, 1); glVertex2f(x + drawWidth, y + drawHeight);
            glTexCoord2f(0, 1); glVertex2f(x, y + drawHeight);
        glEnd();
        
        // Draw highlight over selected slot
        if (hotbarHighlightTexture != 0) {
            float slotWidth = drawWidth / SLOT_COUNT;
            float highlightX = x + (selectedSlot * slotWidth);
            float highlightScale = scale;
            float highlightDrawWidth = highlightWidth * highlightScale;
            float highlightDrawHeight = highlightHeight * highlightScale;
            
            highlightX += (slotWidth - highlightDrawWidth) / 2.0f;
            float highlightY = y + (drawHeight - highlightDrawHeight) / 2.0f;
            
            glBindTexture(GL_TEXTURE_2D, hotbarHighlightTexture);
            glBegin(GL_QUADS);
                glTexCoord2f(0, 0); glVertex2f(highlightX, highlightY);
                glTexCoord2f(1, 0); glVertex2f(highlightX + highlightDrawWidth, highlightY);
                glTexCoord2f(1, 1); glVertex2f(highlightX + highlightDrawWidth, highlightY + highlightDrawHeight);
                glTexCoord2f(0, 1); glVertex2f(highlightX, highlightY + highlightDrawHeight);
            glEnd();
        }
        
        // Draw 3D block icons in each slot
        float slotWidth = drawWidth / SLOT_COUNT;
        float iconSize = slotWidth * 0.7f; // Icon takes 70% of slot
        
        for (int i = 0; i < SLOT_COUNT; i++) {
            BlockType blockType = slots[i];
            if (blockType == BlockType::AIR) continue;
            
            // Check if we have a 3D icon for this block
            auto it = blockIconTextures.find(blockType);
            if (it == blockIconTextures.end()) continue;
            
            // Calculate icon position (centered in slot)
            float iconX = x + (i * slotWidth) + (slotWidth - iconSize) / 2.0f;
            float iconY = y + (drawHeight - iconSize) / 2.0f;
            
            glBindTexture(GL_TEXTURE_2D, it->second);
            glBegin(GL_QUADS);
                glTexCoord2f(0, 0); glVertex2f(iconX, iconY);
                glTexCoord2f(1, 0); glVertex2f(iconX + iconSize, iconY);
                glTexCoord2f(1, 1); glVertex2f(iconX + iconSize, iconY + iconSize);
                glTexCoord2f(0, 1); glVertex2f(iconX, iconY + iconSize);
            glEnd();
        }
        
        // Restore OpenGL state
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_BLEND);
        
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
        
        // CRITICAL: Restore viewport to original value
        glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
        glEnable(GL_DEPTH_TEST);
        glUseProgram(prevProgram);
    }
    
    void cleanup() {
        if (hotbarTexture != 0) {
            glDeleteTextures(1, &hotbarTexture);
            hotbarTexture = 0;
        }
        if (hotbarHighlightTexture != 0) {
            glDeleteTextures(1, &hotbarHighlightTexture);
            hotbarHighlightTexture = 0;
        }
        for (auto& pair : blockIconTextures) {
            glDeleteTextures(1, &pair.second);
        }
        blockIconTextures.clear();
        if (iconFBO != 0) {
            glDeleteFramebuffers(1, &iconFBO);
            iconFBO = 0;
        }
        if (iconDepthBuffer != 0) {
            glDeleteRenderbuffers(1, &iconDepthBuffer);
            iconDepthBuffer = 0;
        }
    }
};

#endif
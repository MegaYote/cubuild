#ifndef CHUNK_H
#define CHUNK_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <map>
#include "Block.h"
#include "Texture.h"
#include <cstring>

// Constants for chunk dimensions
static constexpr int CHUNK_SIZE = 16;
static constexpr int CHUNK_HEIGHT = 128;  // Vertical height limit

class Chunk {
public:
    Block blocks[CHUNK_SIZE][CHUNK_HEIGHT][CHUNK_SIZE];  // 16x128x16
    glm::vec3 position;
    
    GLuint VAO, VBO, EBO;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    int indexCount;
    bool needsRebuild;
    
    // Neighbor chunks for cross-chunk face culling
    Chunk* neighborPosX;
    Chunk* neighborNegX;
    Chunk* neighborPosZ;
    Chunk* neighborNegZ;
    
    Chunk(glm::vec3 pos) : position(pos), VAO(0), VBO(0), EBO(0), indexCount(0), needsRebuild(true),
                   neighborPosX(nullptr), neighborNegX(nullptr), 
                   neighborPosZ(nullptr), neighborNegZ(nullptr) {
    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int y = 0; y < CHUNK_HEIGHT; y++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                blocks[x][y][z] = Block(BlockType::AIR);
            }
        }
    }
    }
    
    ~Chunk() {
        cleanup();
    }
    
    void setBlock(int x, int y, int z, BlockType type) {
    if (x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE) {
        blocks[x][y][z] = Block(type);
        needsRebuild = true;
    }
    }
    
    Block* getBlock(int x, int y, int z) {
    if (x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE) {
        return &blocks[x][y][z];
    }
    return nullptr;
    }
    
    bool isBlockSolid(int x, int y, int z) {
    // Check within this chunk
    if (x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE) {
        return blocks[x][y][z].isSolid();
    }
    
    // Check neighboring chunks for boundary faces
    if (x < 0 && neighborNegX) {
        return neighborNegX->blocks[CHUNK_SIZE - 1][y][z].isSolid();
    }
    if (x >= CHUNK_SIZE && neighborPosX) {
        return neighborPosX->blocks[0][y][z].isSolid();
    }
    if (z < 0 && neighborNegZ) {
        return neighborNegZ->blocks[x][y][CHUNK_SIZE - 1].isSolid();
    }
    if (z >= CHUNK_SIZE && neighborPosZ) {
        return neighborPosZ->blocks[x][y][0].isSolid();
    }
    
    // Out of bounds = air
    return false;
    }
    
    void generateMesh() {
        vertices.clear();
        indices.clear();
        
        // Use greedy meshing for each axis
        greedyMeshY(); // Top and bottom faces
        greedyMeshX(); // Left and right faces
        greedyMeshZ(); // Front and back faces
        
        indexCount = indices.size();
        setupMesh();
        needsRebuild = false;
    }
    
    void render() {
        if (indexCount > 0) {
            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
    }
    
    void cleanup() {
        if (VAO != 0) {
            glDeleteVertexArrays(1, &VAO);
            glDeleteBuffers(1, &VBO);
            glDeleteBuffers(1, &EBO);
            VAO = VBO = EBO = 0;
        }
    }

    private:
    // Greedy meshing for Y axis (top/bottom faces)
    void greedyMeshY() {
        bool visited[CHUNK_SIZE][CHUNK_SIZE];
        
        // For each horizontal layer
        for (int y = 0; y < CHUNK_HEIGHT; y++) {  // Changed from CHUNK_SIZE
            // Top faces
            std::memset(visited, 0, sizeof(visited));
            for (int z = 0; z < CHUNK_SIZE; z++) {
                for (int x = 0; x < CHUNK_SIZE; x++) {
                    if (visited[x][z]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x, y + 1, z)) continue; // Face is hidden
                    
                    // Found a face, now expand it
                    int width = 1;
                    int height = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    // Expand in X direction
                    while (x + width < CHUNK_SIZE &&
                           !visited[x + width][z] &&
                           blocks[x + width][y][z].type == type &&
                           blocks[x + width][y][z].isSolid() &&
                           !isBlockSolid(x + width, y + 1, z)) {
                        width++;
                    }
                    
                    // Expand in Z direction
                    bool canExpand = true;
                    while (z + height < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < width; i++) {
                            if (visited[x + i][z + height] ||
                                blocks[x + i][y][z + height].type != type ||
                                !blocks[x + i][y][z + height].isSolid() ||
                                isBlockSolid(x + i, y + 1, z + height)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) height++;
                    }

                    // Mark as visited
                    for (int i = 0; i < width; i++) {
                        for (int j = 0; j < height; j++) {
                            visited[x + i][z + j] = true;
                        }
                    }

                    // Add the merged face
                    addGreedyFace(x, y + 1, z, width, height, 0, type);
                }
            }
            
            // Bottom faces
            std::memset(visited, 0, sizeof(visited));
            for (int z = 0; z < CHUNK_SIZE; z++) {
                for (int x = 0; x < CHUNK_SIZE; x++) {
                    if (visited[x][z]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x, y - 1, z)) continue;
                    
                    int width = 1;
                    int height = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    while (x + width < CHUNK_SIZE &&
                           !visited[x + width][z] &&
                           blocks[x + width][y][z].type == type &&
                           blocks[x + width][y][z].isSolid() &&
                           !isBlockSolid(x + width, y - 1, z)) {
                        width++;
                    }
                    
                    bool canExpand = true;
                    while (z + height < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < width; i++) {
                            if (visited[x + i][z + height] ||
                                blocks[x + i][y][z + height].type != type ||
                                !blocks[x + i][y][z + height].isSolid() ||
                                isBlockSolid(x + i, y - 1, z + height)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) height++;
                    }
                    
                    for (int i = 0; i < width; i++) {
                        for (int j = 0; j < height; j++) {
                            visited[x + i][z + j] = true;
                        }
                    }
                    
                    addGreedyFace(x, y, z, width, height, 1, type);
                }
            }
        }
    }
    
    // Greedy meshing for X axis (left/right faces)
    void greedyMeshX() {
        // visited tracks [Y][Z] for X-axis meshing
        bool visited[CHUNK_HEIGHT][CHUNK_SIZE];
        
        for (int x = 0; x < CHUNK_SIZE; x++) {
    // Right faces
    std::memset(visited, 0, sizeof(visited));
    for (int y = 0; y < CHUNK_HEIGHT; y++) {  // Changed
        for (int z = 0; z < CHUNK_SIZE; z++) {
                    if (visited[y][z]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x + 1, y, z)) continue;
                    
                    int height = 1;
                    int depth = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    while (y + height < CHUNK_HEIGHT &&
                           !visited[y + height][z] &&
                           blocks[x][y + height][z].type == type &&
                           blocks[x][y + height][z].isSolid() &&
                           !isBlockSolid(x + 1, y + height, z)) {
                        height++;
                    }
                    
                    bool canExpand = true;
                    while (z + depth < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < height; i++) {
                            if (visited[y + i][z + depth] ||
                                blocks[x][y + i][z + depth].type != type ||
                                !blocks[x][y + i][z + depth].isSolid() ||
                                isBlockSolid(x + 1, y + i, z + depth)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) depth++;
                    }
                    
                    for (int i = 0; i < height; i++) {
                        for (int j = 0; j < depth; j++) {
                            visited[y + i][z + j] = true;
                        }
                    }
                    
                    addGreedyFace(x + 1, y, z, height, depth, 2, type);
                }
            }
            
            // Left faces
            std::memset(visited, 0, sizeof(visited));
            for (int y = 0; y < CHUNK_HEIGHT; y++) {
                for (int z = 0; z < CHUNK_SIZE; z++) {
                    if (visited[y][z]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x - 1, y, z)) continue;
                    
                    int height = 1;
                    int depth = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    while (y + height < CHUNK_HEIGHT &&
                           !visited[y + height][z] &&
                           blocks[x][y + height][z].type == type &&
                           blocks[x][y + height][z].isSolid() &&
                           !isBlockSolid(x - 1, y + height, z)) {
                        height++;
                    }
                    
                    bool canExpand = true;
                    while (z + depth < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < height; i++) {
                            if (visited[y + i][z + depth] ||
                                blocks[x][y + i][z + depth].type != type ||
                                !blocks[x][y + i][z + depth].isSolid() ||
                                isBlockSolid(x - 1, y + i, z + depth)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) depth++;
                    }
                    
                    for (int i = 0; i < height; i++) {
                        for (int j = 0; j < depth; j++) {
                            visited[y + i][z + j] = true;
                        }
                    }
                    
                    addGreedyFace(x, y, z, height, depth, 3, type);
                }
            }
        }
    }
    
    // Greedy meshing for Z axis (front/back faces)
    void greedyMeshZ() {
        // visited tracks [X][Y] for Z-axis meshing
        bool visited[CHUNK_SIZE][CHUNK_HEIGHT];
        
        for (int z = 0; z < CHUNK_SIZE; z++) {
    // Front faces
    std::memset(visited, 0, sizeof(visited));
    for (int y = 0; y < CHUNK_HEIGHT; y++) {  // Changed
        for (int x = 0; x < CHUNK_SIZE; x++) {
                    if (visited[x][y]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x, y, z + 1)) continue;
                    
                    int width = 1;
                    int height = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    while (x + width < CHUNK_SIZE &&
                           !visited[x + width][y] &&
                           blocks[x + width][y][z].type == type &&
                           blocks[x + width][y][z].isSolid() &&
                           !isBlockSolid(x + width, y, z + 1)) {
                        width++;
                    }
                    
                    bool canExpand = true;
                    while (y + height < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < width; i++) {
                            if (visited[x + i][y + height] ||
                                blocks[x + i][y + height][z].type != type ||
                                !blocks[x + i][y + height][z].isSolid() ||
                                isBlockSolid(x + i, y + height, z + 1)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) height++;
                    }
                    
                    for (int i = 0; i < width; i++) {
                        for (int j = 0; j < height; j++) {
                            visited[x + i][y + j] = true;
                        }
                    }
                    
                    addGreedyFace(x, y, z + 1, width, height, 4, type);
                }
            }
            
            // Back faces
            std::memset(visited, 0, sizeof(visited));
            for (int y = 0; y < CHUNK_HEIGHT; y++) {
                for (int x = 0; x < CHUNK_SIZE; x++) {
                    if (visited[x][y]) continue;
                    if (!blocks[x][y][z].isSolid()) continue;
                    if (isBlockSolid(x, y, z - 1)) continue;
                    
                    int width = 1;
                    int height = 1;
                    BlockType type = blocks[x][y][z].type;
                    
                    while (x + width < CHUNK_SIZE &&
                           !visited[x + width][y] &&
                           blocks[x + width][y][z].type == type &&
                           blocks[x + width][y][z].isSolid() &&
                           !isBlockSolid(x + width, y, z - 1)) {
                        width++;
                    }
                    
                    bool canExpand = true;
                    while (y + height < CHUNK_SIZE && canExpand) {
                        for (int i = 0; i < width; i++) {
                            if (visited[x + i][y + height] ||
                                blocks[x + i][y + height][z].type != type ||
                                !blocks[x + i][y + height][z].isSolid() ||
                                isBlockSolid(x + i, y + height, z - 1)) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (canExpand) height++;
                    }
                    
                    for (int i = 0; i < width; i++) {
                        for (int j = 0; j < height; j++) {
                            visited[x + i][y + j] = true;
                        }
                    }
                    
                    addGreedyFace(x, y, z, width, height, 5, type);
                }
            }
        }
    }
    
    void addGreedyFace(int x, int y, int z, int width, int height, int face, BlockType type) {
    glm::vec3 basePos = position + glm::vec3(x, y, z);
    glm::vec3 color = glm::vec3(1.0f, 1.0f, 1.0f);
    
    // Slightly darken sides for better depth perception
    if (face == 2 || face == 3) color *= 0.85f; // X faces (left/right)
    if (face == 4 || face == 5) color *= 0.92f; // Z faces (front/back)
    if (face == 1) color *= 0.5f; // Bottom face
    
    unsigned int startIndex = vertices.size() / 12;
    glm::vec3 v[4];
    
    // Define vertex positions based on face
    switch(face) {
        case 0: // Top (+Y)
            v[0] = basePos + glm::vec3(0, 0, height);
            v[1] = basePos + glm::vec3(width, 0, height);
            v[2] = basePos + glm::vec3(width, 0, 0);
            v[3] = basePos + glm::vec3(0, 0, 0);
            break;
        case 1: // Bottom (-Y)
            v[0] = basePos + glm::vec3(0, 0, 0);
            v[1] = basePos + glm::vec3(width, 0, 0);
            v[2] = basePos + glm::vec3(width, 0, height);
            v[3] = basePos + glm::vec3(0, 0, height);
            break;
        case 2: // Right (+X)
            v[0] = basePos + glm::vec3(0, 0, height);
            v[1] = basePos + glm::vec3(0, 0, 0);
            v[2] = basePos + glm::vec3(0, width, 0);
            v[3] = basePos + glm::vec3(0, width, height);
            break;
        case 3: // Left (-X)
            v[0] = basePos + glm::vec3(0, 0, 0);
            v[1] = basePos + glm::vec3(0, 0, height);
            v[2] = basePos + glm::vec3(0, width, height);
            v[3] = basePos + glm::vec3(0, width, 0);
            break;
        case 4: // Front (+Z)
            v[0] = basePos + glm::vec3(0, 0, 0);
            v[1] = basePos + glm::vec3(width, 0, 0);
            v[2] = basePos + glm::vec3(width, height, 0);
            v[3] = basePos + glm::vec3(0, height, 0);
            break;
        case 5: // Back (-Z)
            v[0] = basePos + glm::vec3(width, 0, 0);
            v[1] = basePos + glm::vec3(0, 0, 0);
            v[2] = basePos + glm::vec3(0, height, 0);
            v[3] = basePos + glm::vec3(width, height, 0);
            break;
    }
    
    // Get tile coordinates for this block type and face
    int tileCol, tileRow;
    Block(type).getTileCoords(face, tileCol, tileRow);
    
    // Get UV rectangle from atlas
    glm::vec4 tileUV(0.0f, 0.0f, 1.0f, 1.0f);
    if (gAtlas && gAtlas->isValid()) {
        tileUV = gAtlas->getTileUV(tileCol, tileRow);
    }
    
    float uBase = tileUV.x;
    float vBase = tileUV.y;
    float tileU = tileUV.z - tileUV.x;
    float tileV = tileUV.w - tileUV.y;
    
    // For each vertex, compute UVs in world-space (will tile per-block via fract in shader)
    for (int i = 0; i < 4; i++) {
        float worldX = v[i].x;
        float worldY = v[i].y;
        float worldZ = v[i].z;
        
        float uCoord = 0.0f;
        float vCoord = 0.0f;
        
        // Map world coordinates to UV space based on face orientation
        // This ensures texture repeats per-block in world space
        switch (face) {
            case 0: // Top (+Y): U = X, V = Z
            case 1: // Bottom (-Y): U = X, V = Z
                uCoord = worldX;
                vCoord = worldZ;
                break;
            case 2: // Right (+X): U = Z, V = Y
            case 3: // Left (-X): U = Z, V = Y
                uCoord = worldZ;
                vCoord = worldY;
                break;
            case 4: // Front (+Z): U = X, V = Y
            case 5: // Back (-Z): U = X, V = Y
                uCoord = worldX;
                vCoord = worldY;
                break;
        }
        
        // Vertex layout: position(3), color(3), localUV(2), tileRect(4)
        vertices.push_back(v[i].x);
        vertices.push_back(v[i].y);
        vertices.push_back(v[i].z);
        
        // Color
        vertices.push_back(color.r);
        vertices.push_back(color.g);
        vertices.push_back(color.b);
        
        // World-space UVs (will be fract()'ed per-block in shader)
        vertices.push_back(uCoord);
        vertices.push_back(vCoord);
        
        // Tile rectangle: uBase, vBase, tileU, tileV
        vertices.push_back(uBase);
        vertices.push_back(vBase);
        vertices.push_back(tileU);
        vertices.push_back(tileV);
    }
    
    // Indices
    indices.push_back(startIndex + 0);
    indices.push_back(startIndex + 1);
    indices.push_back(startIndex + 2);
    indices.push_back(startIndex + 2);
    indices.push_back(startIndex + 3);
    indices.push_back(startIndex + 0);
}
    
    void setupMesh() {
        if (VAO != 0) {
            cleanup();
        }
        // Diagnostic: scan vertices for high-red color or positions near suspicious coordinates
            int diagCount = 0;
            const int DIAG_MAX = 5; // limit messages per chunk to avoid console spam
            for (size_t i = 0; i + 11 < vertices.size() && diagCount < DIAG_MAX; i += 12) {
                float vx = vertices[i + 0];
                float vy = vertices[i + 1];
                float vz = vertices[i + 2];
                float vr = vertices[i + 3];
                float vg = vertices[i + 4];
                float vb = vertices[i + 5];
            // Check for mostly-red colors (allow slight variations)
            if (vr > 0.9f && vg < 0.2f && vb < 0.2f) {
                std::cout << "[DIAG] Chunk at " << position.x << "," << position.y << "," << position.z
                          << " contains mostly-red vertex at world pos: " << vx << "," << vy << "," << vz << " color=" << vr << "," << vg << "," << vb << std::endl;
                diagCount++;
            }
            // Check for vertex near reported coordinates (approx)
            if (fabs(vx - 640.0f) < 2.0f && fabs(vy - 358.0f) < 2.0f && fabs(vz - 0.0f) < 2.0f) {
                std::cout << "[DIAG] Vertex near suspicious coords in chunk at " << position.x << "," << position.y << "," << position.z
                          << " vertex: " << vx << "," << vy << "," << vz << " color=" << vr << "," << vg << "," << vb << std::endl;
            }
        }
        // Sanity checks: ensure vertex count is multiple of 12 floats per vertex
        if (vertices.size() % 12 != 0) {
            std::cout << "[WARN] Chunk at " << position.x << "," << position.y << "," << position.z
                      << " has vertices.size()=" << vertices.size() << " which is not divisible by 12 (floats per vertex)" << std::endl;
        }
        std::cout << "[MESH] Uploading chunk at " << position.x << "," << position.y << "," << position.z
                  << " (vertices=" << (vertices.size() / 12) << ", indices=" << indices.size() << ")" << std::endl;
        
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        
        glBindVertexArray(VAO);
        
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        
    // New stride: 12 floats per vertex
    const GLsizei STRIDE = 12 * sizeof(float);
    // position (location=0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)0);
    glEnableVertexAttribArray(0);
    // color (location=1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // localUV (location=2) - block-space UVs
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, STRIDE, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    // tileRect (location=3) - uBase, vBase, tileU, tileV
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, STRIDE, (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);
        
        glBindVertexArray(0);
    }
};

#endif
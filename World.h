#ifndef WORLD_H
#define WORLD_H

#include <map>
#include <memory>
#include <vector>
#include <glm/glm.hpp>
#include "Chunk.h"  // This brings in CHUNK_SIZE and CHUNK_HEIGHT
#include "FastNoiseLite.h"
#include "shader.h"

// Helper to hash chunk coordinates for map
struct ChunkCoord {
    int x, z;
    
    ChunkCoord(int x, int z) : x(x), z(z) {}
    
    bool operator<(const ChunkCoord& other) const {
        if (x != other.x) return x < other.x;
        return z < other.z;
    }
    
    bool operator==(const ChunkCoord& other) const {
        return x == other.x && z == other.z;
    }
};

class World {
public:
    std::map<ChunkCoord, std::unique_ptr<Chunk>> chunks;
    FastNoiseLite noise;
    int seed;
    int renderDistance;
    
    // Track player position for chunk management
    int lastPlayerChunkX;
    int lastPlayerChunkZ;
    
    World(int worldSeed = 1337, int renderDist = 8) 
        : seed(worldSeed), renderDistance(renderDist), 
          lastPlayerChunkX(INT_MAX), lastPlayerChunkZ(INT_MAX) {
        
        // Configure noise for terrain generation
        noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
        noise.SetSeed(seed);
        noise.SetFrequency(0.02f);
        noise.SetFractalType(FastNoiseLite::FractalType_FBm);
        noise.SetFractalOctaves(4);
    }
    
    void generateChunk(int chunkX, int chunkZ) {
        ChunkCoord coord(chunkX, chunkZ);
        
        // Check if chunk already exists
        if (chunks.find(coord) != chunks.end()) {
            return;
        }
        
        // Create new chunk
        glm::vec3 chunkPos(chunkX * CHUNK_SIZE, 0, chunkZ * CHUNK_SIZE);
        auto chunk = std::make_unique<Chunk>(chunkPos);
        
        // Generate terrain for this chunk
        generateTerrain(chunk.get(), chunkX, chunkZ);
        
        // Add to world first (so neighbors can find it)
        chunks[coord] = std::move(chunk);
        
        // Link neighbors
        linkChunkNeighbors(chunkX, chunkZ);
        
        // Also update neighbors' neighbor pointers
        linkChunkNeighbors(chunkX + 1, chunkZ);
        linkChunkNeighbors(chunkX - 1, chunkZ);
        linkChunkNeighbors(chunkX, chunkZ + 1);
        linkChunkNeighbors(chunkX, chunkZ - 1);
        
        // Generate mesh with neighbor info
        chunks[coord]->generateMesh();

        // Debug: detailed mesh generation report
    std::cout << "Generated chunk (" << chunkX << "," << chunkZ << "):"
        << " vertices=" << chunks[coord]->vertices.size()/12  // 12 floats per vertex
                  << " indices=" << chunks[coord]->indexCount
                  << " pos=" << chunks[coord]->position.x << "," 
                  << chunks[coord]->position.y << "," 
                  << chunks[coord]->position.z << std::endl;        // Regenerate neighboring chunk meshes to hide internal faces
        regenerateChunkMeshIfExists(chunkX + 1, chunkZ);
        regenerateChunkMeshIfExists(chunkX - 1, chunkZ);
        regenerateChunkMeshIfExists(chunkX, chunkZ + 1);
        regenerateChunkMeshIfExists(chunkX, chunkZ - 1);
    }
    
    void linkChunkNeighbors(int chunkX, int chunkZ) {
        Chunk* chunk = getChunk(chunkX, chunkZ);
        if (!chunk) return;
        
        chunk->neighborPosX = getChunk(chunkX + 1, chunkZ);
        chunk->neighborNegX = getChunk(chunkX - 1, chunkZ);
        chunk->neighborPosZ = getChunk(chunkX, chunkZ + 1);
        chunk->neighborNegZ = getChunk(chunkX, chunkZ - 1);
    }
    
    void regenerateChunkMeshIfExists(int chunkX, int chunkZ) {
        Chunk* chunk = getChunk(chunkX, chunkZ);
        if (chunk) {
            chunk->generateMesh();
        }
    }
    
    void updateChunksAroundPlayer(glm::vec3 playerPos) {
        // Convert player position to chunk coordinates
        int playerChunkX = (int)floor(playerPos.x / CHUNK_SIZE);
        int playerChunkZ = (int)floor(playerPos.z / CHUNK_SIZE);
        
        // Only update if player moved to a new chunk
        if (playerChunkX == lastPlayerChunkX && playerChunkZ == lastPlayerChunkZ) {
            return;
        }
        
        lastPlayerChunkX = playerChunkX;
        lastPlayerChunkZ = playerChunkZ;
        
        // Generate chunks around player
        for (int x = playerChunkX - renderDistance; x <= playerChunkX + renderDistance; x++) {
            for (int z = playerChunkZ - renderDistance; z <= playerChunkZ + renderDistance; z++) {
                // Optional: use circular render distance instead of square
                int dx = x - playerChunkX;
                int dz = z - playerChunkZ;
                if (dx * dx + dz * dz <= renderDistance * renderDistance) {
                    generateChunk(x, z);
                }
            }
        }
        
        // Unload distant chunks
        unloadDistantChunks(playerChunkX, playerChunkZ);
    }
    
    void unloadDistantChunks(int playerChunkX, int playerChunkZ) {
        std::vector<ChunkCoord> chunksToRemove;
        int unloadDistance = renderDistance + 2; // Keep a buffer zone
        
        for (auto& pair : chunks) {
            int dx = pair.first.x - playerChunkX;
            int dz = pair.first.z - playerChunkZ;
            int distanceSquared = dx * dx + dz * dz;
            
            if (distanceSquared > unloadDistance * unloadDistance) {
                chunksToRemove.push_back(pair.first);
            }
        }
        
        // Remove chunks
        for (auto& coord : chunksToRemove) {
            chunks.erase(coord);
        }
    }
    
    void generateTerrain(Chunk* chunk, int chunkX, int chunkZ) {
        std::cout << "Generating terrain for chunk (" << chunkX << "," << chunkZ << ")..." << std::endl;
        int worldOffsetX = chunkX * CHUNK_SIZE;
        int worldOffsetZ = chunkZ * CHUNK_SIZE;
    
    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int z = 0; z < CHUNK_SIZE; z++) {
            int worldX = worldOffsetX + x;
            int worldZ = worldOffsetZ + z;
            
            // Get height from noise
            float noiseValue = noise.GetNoise((float)worldX, (float)worldZ);
            
            // Scale to height range (max 64 for terrain generation)
            int maxTerrainHeight = 64;  // Terrain won't generate above this
            int minHeight = 4;
            int height = minHeight + (int)((noiseValue + 1.0f) * 0.5f * (maxTerrainHeight - minHeight));
            
            // Clamp height to valid range
            if (height < 0) height = 0;
            if (height >= CHUNK_HEIGHT) height = CHUNK_HEIGHT - 1;
            
            // Debug: Print first block's height in chunk
            if (x == 0 && z == 0) {
                std::cout << "  First block height: " << height << std::endl;
            }
            
            // Fill from bottom to height
            for (int y = 0; y <= height; y++) {
                BlockType blockType;
                
                if (y == height) {
                    if (height < 8) {
                        blockType = BlockType::SAND;
                    } else {
                        blockType = BlockType::GRASS;
                    }
                } else if (y >= height - 3) {
                    blockType = BlockType::DIRT;
                } else {
                    blockType = BlockType::STONE;
                }
                
                chunk->setBlock(x, y, z, blockType);
            }
        }
    }
    }
    
    void generateInitialChunks(glm::vec3 startPos) {
        int startChunkX = (int)floor(startPos.x / CHUNK_SIZE);
        int startChunkZ = (int)floor(startPos.z / CHUNK_SIZE);
        
        lastPlayerChunkX = startChunkX;
        lastPlayerChunkZ = startChunkZ;
        
        // Generate initial chunks
        for (int x = startChunkX - renderDistance; x <= startChunkX + renderDistance; x++) {
            for (int z = startChunkZ - renderDistance; z <= startChunkZ + renderDistance; z++) {
                int dx = x - startChunkX;
                int dz = z - startChunkZ;
                if (dx * dx + dz * dz <= renderDistance * renderDistance) {
                    generateChunk(x, z);
                }
            }
        }
    }
    
    void render(Shader& shader) {
        for (auto& pair : chunks) {
            glm::mat4 model = glm::mat4(1.0f);
            shader.setMat4("model", model);
            pair.second->render();
        }
    }
    
    Chunk* getChunk(int chunkX, int chunkZ) {
        ChunkCoord coord(chunkX, chunkZ);
        auto it = chunks.find(coord);
        if (it != chunks.end()) {
            return it->second.get();
        }
        return nullptr;
    }
    
    





    bool setBlockAndUpdate(int worldX, int worldY, int worldZ, BlockType type) {
    // Use floor division for proper negative coordinate handling
    int chunkX = (int)floor((float)worldX / CHUNK_SIZE);
    int chunkZ = (int)floor((float)worldZ / CHUNK_SIZE);
    
    Chunk* chunk = getChunk(chunkX, chunkZ);
    if (!chunk) return false;
    
    // Calculate local coordinates properly
    int localX = worldX - (chunkX * CHUNK_SIZE);
    int localY = worldY;
    int localZ = worldZ - (chunkZ * CHUNK_SIZE);
    
    // Validate coordinates are in bounds
    if (localX < 0 || localX >= CHUNK_SIZE || 
        localY < 0 || localY >= CHUNK_HEIGHT ||  // Changed
        localZ < 0 || localZ >= CHUNK_SIZE) {
        return false;
    }
    
    // Set the block
    chunk->setBlock(localX, localY, localZ, type);
    
    // Regenerate this chunk's mesh
    chunk->generateMesh();
    
    // If block is on chunk boundary, regenerate neighbors too
    if (localX == 0) regenerateChunkMeshIfExists(chunkX - 1, chunkZ);
    if (localX == CHUNK_SIZE - 1) regenerateChunkMeshIfExists(chunkX + 1, chunkZ);
    if (localZ == 0) regenerateChunkMeshIfExists(chunkX, chunkZ - 1);
    if (localZ == CHUNK_SIZE - 1) regenerateChunkMeshIfExists(chunkX, chunkZ + 1);
    
    return true;
    }
    
    bool breakBlock(int worldX, int worldY, int worldZ) {
        return setBlockAndUpdate(worldX, worldY, worldZ, BlockType::AIR);
    }
    
    bool placeBlock(int worldX, int worldY, int worldZ, BlockType type) {
        // Make sure we're not placing in an existing solid block
        Block* existingBlock = getBlock(worldX, worldY, worldZ);
        if (existingBlock && existingBlock->isSolid()) {
            return false;
        }
        return setBlockAndUpdate(worldX, worldY, worldZ, type);
    }
    


    Block* getBlock(int worldX, int worldY, int worldZ) {
    // Use floor division for proper negative coordinate handling
    int chunkX = (int)floor((float)worldX / CHUNK_SIZE);
    int chunkZ = (int)floor((float)worldZ / CHUNK_SIZE);
    
    Chunk* chunk = getChunk(chunkX, chunkZ);
    if (!chunk) return nullptr;
    
    // Calculate local coordinates properly
    int localX = worldX - (chunkX * CHUNK_SIZE);
    int localY = worldY;
    int localZ = worldZ - (chunkZ * CHUNK_SIZE);
    
    // Validate local coordinates
    if (localX < 0 || localX >= CHUNK_SIZE || 
        localY < 0 || localY >= CHUNK_HEIGHT ||  // Changed
        localZ < 0 || localZ >= CHUNK_SIZE) {
        return nullptr;
    }
    
    return chunk->getBlock(localX, localY, localZ);
    }




    


    
    void cleanup() {
        chunks.clear();
    }
};

#endif
#ifndef BLOCKUPDATER_H
#define BLOCKUPDATER_H

#include "World.h"
#include "Block.h"
#include <random>
#include <vector>

class BlockUpdater {
private:
    World* world;
    std::mt19937 rng;
    float updateTimer;

    // Minecraft grass spreads roughly every 20-60 seconds per eligible block
    // We'll check blocks randomly with appropriate probability
    static constexpr float UPDATE_INTERVAL = 0.5f; // Check every 0.5 seconds
    static constexpr int UPDATES_PER_TICK = 10;     // Random blocks to check per interval

    // Grass spreading chances (per check)
    static constexpr float DIRT_TO_SPREADING_CHANCE = 0.01f;  // 1% per check
    static constexpr float SPREADING_TO_GRASS_CHANCE = 0.02f; // 2% per check (faster second phase)

public:
    BlockUpdater(World* w) : world(w), rng(std::random_device{}()), updateTimer(0.0f) {}

    void update(float deltaTime) {
        updateTimer += deltaTime;

        if (updateTimer >= UPDATE_INTERVAL) {
            updateTimer = 0.0f;
            performRandomUpdates();
        }
    }

    void performRandomUpdates() {
        // Get all loaded chunks
        std::vector<glm::ivec2> chunkPositions;
        for (const auto& pair : world->chunks) {
            chunkPositions.push_back(glm::ivec2(pair.first.x, pair.first.z));
        }

        if (chunkPositions.empty()) return;

        // Randomly select blocks to update
        for (int i = 0; i < UPDATES_PER_TICK; i++) {
            // Pick random chunk
            int chunkIdx = rng() % chunkPositions.size();
            glm::ivec2 chunkPos = chunkPositions[chunkIdx];

            // Pick random position in chunk
            int localX = rng() % CHUNK_SIZE;
            int localY = rng() % CHUNK_HEIGHT;
            int localZ = rng() % CHUNK_SIZE;

            int worldX = chunkPos.x * CHUNK_SIZE + localX;
            int worldY = localY;
            int worldZ = chunkPos.y * CHUNK_SIZE + localZ;

            updateBlock(worldX, worldY, worldZ);
        }
    }

    void updateBlock(int x, int y, int z) {
        Block* block = world->getBlock(x, y, z);
        if (!block) return;

        if (block->type == BlockType::DIRT) {
            trySpreadGrassToDirt(x, y, z);
        }
        else if (block->type == BlockType::GRASS_SPREADING) {
            tryCompleteGrassSpread(x, y, z);
        }
    }

    void trySpreadGrassToDirt(int x, int y, int z) {
        // Check if there's a block directly above (grass needs light)
        Block* above = world->getBlock(x, y + 1, z);
        if (above && above->isSolid()) {
            return; // Blocked from light, can't spread
        }

        // Check if any adjacent grass blocks exist (not directly above/below)
        std::vector<glm::ivec3> neighbors = {
            // Horizontal neighbors
            {x + 1, y, z}, {x - 1, y, z},
            {x, y, z + 1}, {x, y, z - 1},
            // Diagonal horizontal
            {x + 1, y, z + 1}, {x + 1, y, z - 1},
            {x - 1, y, z + 1}, {x - 1, y, z - 1},
            // One level up (diagonal)
            {x + 1, y + 1, z}, {x - 1, y + 1, z},
            {x, y + 1, z + 1}, {x, y + 1, z - 1},
            {x + 1, y + 1, z + 1}, {x + 1, y + 1, z - 1},
            {x - 1, y + 1, z + 1}, {x - 1, y + 1, z - 1},
            // One level down (diagonal)
            {x + 1, y - 1, z}, {x - 1, y - 1, z},
            {x, y - 1, z + 1}, {x, y - 1, z - 1},
            {x + 1, y - 1, z + 1}, {x + 1, y - 1, z - 1},
            {x - 1, y - 1, z + 1}, {x - 1, y - 1, z - 1}
        };

        bool hasGrassNeighbor = false;
        for (const auto& pos : neighbors) {
            Block* neighbor = world->getBlock(pos.x, pos.y, pos.z);
            if (neighbor && (neighbor->type == BlockType::GRASS || neighbor->type == BlockType::GRASS_SPREADING)) {
                hasGrassNeighbor = true;
                break;
            }
        }

        if (!hasGrassNeighbor) return;

        // Random chance to start spreading
        float chance = (float)rng() / (float)rng.max();
        if (chance < DIRT_TO_SPREADING_CHANCE) {
            world->setBlockAndUpdate(x, y, z, BlockType::GRASS_SPREADING);
        }
    }

    void tryCompleteGrassSpread(int x, int y, int z) {
        // Random chance to complete the spread
        float chance = (float)rng() / (float)rng.max();
        if (chance < SPREADING_TO_GRASS_CHANCE) {
            world->setBlockAndUpdate(x, y, z, BlockType::GRASS);
        }
    }
};

#endif
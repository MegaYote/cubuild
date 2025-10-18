#ifndef PHYSICS_H
#define PHYSICS_H

#include <glm/glm.hpp>
#include "World.h"
#include <cmath>

// Axis-Aligned Bounding Box for collision
struct AABB {
    glm::vec3 min;
    glm::vec3 max;
    
    AABB(glm::vec3 position, glm::vec3 size) {
        min = position;
        max = position + size;
    }
    
    bool intersects(const AABB& other) const {
        return (min.x < other.max.x && max.x > other.min.x) &&
               (min.y < other.max.y && max.y > other.min.y) &&
               (min.z < other.max.z && max.z > other.min.z);
    }
};

class Physics {
public:
    // Player dimensions
    static constexpr float PLAYER_WIDTH = 0.6f;
    static constexpr float PLAYER_HEIGHT = 1.8f;
    static constexpr float PLAYER_EYE_HEIGHT = 1.62f;
    
    // Physics constants (tuned for better feel)
    static constexpr float GRAVITY = 20.0f;         // Less aggressive gravity
    static constexpr float JUMP_VELOCITY = 8.0f;    // Jump height
    static constexpr float TERMINAL_VELOCITY = 50.0f;
    
    // Check if AABB collides with any solid block in the world
    static bool checkCollision(World& world, const AABB& box) {
        // Check all blocks that could possibly intersect
        int minX = (int)floor(box.min.x);
        int minY = (int)floor(box.min.y);
        int minZ = (int)floor(box.min.z);
        int maxX = (int)floor(box.max.x);
        int maxY = (int)floor(box.max.y);
        int maxZ = (int)floor(box.max.z);
        
        for (int x = minX; x <= maxX; x++) {
            for (int y = minY; y <= maxY; y++) {
                for (int z = minZ; z <= maxZ; z++) {
                    Block* block = world.getBlock(x, y, z);
                    if (block && block->isSolid()) {
                        AABB blockBox(glm::vec3(x, y, z), glm::vec3(1, 1, 1));
                        if (box.intersects(blockBox)) {
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }
    
    // Move with collision detection - returns actual movement
    static glm::vec3 moveWithCollision(World& world, glm::vec3 position, glm::vec3 velocity, float deltaTime) {
        glm::vec3 movement = velocity * deltaTime;
        glm::vec3 newPos = position;
        
        // Try moving on each axis separately for smooth sliding
        // X axis
        newPos.x += movement.x;
        AABB boxX(newPos - glm::vec3(PLAYER_WIDTH/2, 0, PLAYER_WIDTH/2), 
                  glm::vec3(PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH));
        if (checkCollision(world, boxX)) {
            newPos.x = position.x; // Revert X movement
        }
        
        // Y axis
        newPos.y += movement.y;
        AABB boxY(newPos - glm::vec3(PLAYER_WIDTH/2, 0, PLAYER_WIDTH/2), 
                  glm::vec3(PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH));
        if (checkCollision(world, boxY)) {
            newPos.y = position.y; // Revert Y movement
            velocity.y = 0; // Stop vertical velocity on collision
        }
        
        // Z axis
        newPos.z += movement.z;
        AABB boxZ(newPos - glm::vec3(PLAYER_WIDTH/2, 0, PLAYER_WIDTH/2), 
                  glm::vec3(PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH));
        if (checkCollision(world, boxZ)) {
            newPos.z = position.z; // Revert Z movement
        }
        
        return newPos;
    }
    
    // Check if player is on ground
    static bool isOnGround(World& world, glm::vec3 position) {
        // Check slightly below player
        glm::vec3 checkPos = position - glm::vec3(0, 0.1f, 0);
        AABB box(checkPos - glm::vec3(PLAYER_WIDTH/2, 0, PLAYER_WIDTH/2), 
                 glm::vec3(PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH));
        return checkCollision(world, box);
    }
};

#endif
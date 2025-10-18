#ifndef RAYCAST_H
#define RAYCAST_H

#include <glm/glm.hpp>
#include <cmath>
#include <cfloat>
#include "World.h"

struct RaycastHit {
    bool hit;
    glm::ivec3 blockPos;     // Position of the block that was hit
    glm::ivec3 placePos;     // Position where a new block should be placed
    glm::vec3 hitNormal;     // Normal of the face that was hit
    float distance;
    
    RaycastHit() : hit(false), blockPos(0), placePos(0), hitNormal(0), distance(0) {}
};

class Raycast {
public:
    static RaycastHit castRay(World& world, glm::vec3 origin, glm::vec3 direction, float maxDistance = 10.0f) {
        RaycastHit result;
        
        // Normalize direction
        direction = glm::normalize(direction);
        
        // DDA algorithm for voxel ray traversal
        glm::vec3 rayPos = origin;
        
        // Which direction to step in (+1 or -1)
        glm::ivec3 step;
        step.x = direction.x > 0 ? 1 : -1;
        step.y = direction.y > 0 ? 1 : -1;
        step.z = direction.z > 0 ? 1 : -1;
        
        // Distance to next voxel boundary along each axis
    glm::vec3 tDelta;
    tDelta.x = (direction.x != 0.0f) ? fabsf(1.0f / direction.x) : FLT_MAX;
    tDelta.y = (direction.y != 0.0f) ? fabsf(1.0f / direction.y) : FLT_MAX;
    tDelta.z = (direction.z != 0.0f) ? fabsf(1.0f / direction.z) : FLT_MAX;
        
        // Current voxel position
        glm::ivec3 voxel = glm::ivec3(floor(rayPos.x), floor(rayPos.y), floor(rayPos.z));
        
        // Distance to next voxel boundary along each axis
        glm::vec3 tMax;
        if (direction.x > 0)
            tMax.x = (voxel.x + 1 - rayPos.x) * tDelta.x;
        else
            tMax.x = (rayPos.x - voxel.x) * tDelta.x;
            
        if (direction.y > 0)
            tMax.y = (voxel.y + 1 - rayPos.y) * tDelta.y;
        else
            tMax.y = (rayPos.y - voxel.y) * tDelta.y;
            
        if (direction.z > 0)
            tMax.z = (voxel.z + 1 - rayPos.z) * tDelta.z;
        else
            tMax.z = (rayPos.z - voxel.z) * tDelta.z;
        
        // Track which face we hit
        glm::ivec3 lastVoxel = voxel;
        glm::ivec3 normal(0);
        
        // Step through voxels
        float distance = 0.0f;
        while (distance < maxDistance) {
            // Check if current voxel is solid
            Block* block = world.getBlock(voxel.x, voxel.y, voxel.z);
            if (block && block->isSolid()) {
                result.hit = true;
                result.blockPos = voxel;
                result.placePos = lastVoxel;
                result.hitNormal = glm::vec3(normal);
                result.distance = distance;
                return result;
            }
            
            // Move to next voxel
            lastVoxel = voxel;
            
            if (tMax.x < tMax.y) {
                if (tMax.x < tMax.z) {
                    voxel.x += step.x;
                    distance = tMax.x;
                    tMax.x += tDelta.x;
                    normal = glm::ivec3(-step.x, 0, 0);
                } else {
                    voxel.z += step.z;
                    distance = tMax.z;
                    tMax.z += tDelta.z;
                    normal = glm::ivec3(0, 0, -step.z);
                }
            } else {
                if (tMax.y < tMax.z) {
                    voxel.y += step.y;
                    distance = tMax.y;
                    tMax.y += tDelta.y;
                    normal = glm::ivec3(0, -step.y, 0);
                } else {
                    voxel.z += step.z;
                    distance = tMax.z;
                    tMax.z += tDelta.z;
                    normal = glm::ivec3(0, 0, -step.z);
                }
            }
        }
        
        return result;
    }
};

#endif
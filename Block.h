#ifndef BLOCK_H
#define BLOCK_H

#include <glm/glm.hpp>

enum class BlockType {
    AIR = 0,
    GRASS = 1,
    DIRT = 2,
    STONE = 3,
    SAND = 4,
    GRASS_SPREADING = 5  // Intermediate phase
};

// Forward declare BlockRegistry
class BlockRegistry;

class Block {
public:
    BlockType type;

    Block() : type(BlockType::AIR) {}
    Block(BlockType t) : type(t) {}

    bool isAir() const {
        return type == BlockType::AIR;
    }

    bool isSolid() const;

    // Get tile coordinates (col, row) for a given face
    // face: 0=top, 1=bottom, 2=right(+X), 3=left(-X), 4=front(+Z), 5=back(-Z)
    void getTileCoords(int face, int& col, int& row) const;
};

#endif
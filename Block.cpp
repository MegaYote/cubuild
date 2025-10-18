#include "Block.h"
#include "BlockRegistry.h"

bool Block::isSolid() const {
    return BlockRegistry::isSolid(type);
}

void Block::getTileCoords(int face, int& col, int& row) const {
    BlockRegistry::getTileCoords(type, face, col, row);
}
#include "BlockRegistry.h"

// Static member definitions
std::map<BlockType, BlockDefinition> BlockRegistry::registry;
bool BlockRegistry::initialized = false;
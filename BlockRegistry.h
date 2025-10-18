#ifndef BLOCKREGISTRY_H
#define BLOCKREGISTRY_H

#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include "Block.h"

struct BlockTextures {
    int top[2];      // [col, row]
    int bottom[2];
    int north[2];    // +Z
    int south[2];    // -Z
    int east[2];     // +X
    int west[2];     // -X

    BlockTextures() {
        // Default to [0,0]
        for (int i = 0; i < 2; i++) {
            top[i] = bottom[i] = north[i] = south[i] = east[i] = west[i] = 0;
        }
    }
};

struct BlockDefinition {
    int id;
    std::string name;
    bool solid;
    BlockTextures textures;
};

class BlockRegistry {
private:
    static std::map<BlockType, BlockDefinition> registry;
    static bool initialized;

    // Simple JSON parser for our specific format
    static std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\n\r\"");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\n\r\",");
        return str.substr(first, (last - first + 1));
    }

    static void parseArray(const std::string& str, int* arr, int size) {
        std::string cleaned = str;
        // Remove brackets
        size_t start = cleaned.find('[');
        size_t end = cleaned.find(']');
        if (start != std::string::npos && end != std::string::npos) {
            cleaned = cleaned.substr(start + 1, end - start - 1);
        }

        std::stringstream ss(cleaned);
        std::string item;
        int index = 0;
        while (std::getline(ss, item, ',') && index < size) {
            arr[index++] = std::stoi(trim(item));
        }
    }

public:
    static bool loadFromFile(const std::string& filepath) {
        // For now, just hardcode the blocks
        // TODO: Implement proper JSON parsing later

        BlockDefinition air;
        air.id = 0;
        air.name = "AIR";
        air.solid = false;
        for (int i = 0; i < 2; i++) {
            air.textures.top[i] = air.textures.bottom[i] = 0;
            air.textures.north[i] = air.textures.south[i] = 0;
            air.textures.east[i] = air.textures.west[i] = 0;
        }
        registry[BlockType::AIR] = air;

        BlockDefinition grass;
        grass.id = 1;
        grass.name = "GRASS";
        grass.solid = true;
        // All faces use grass top texture [0, 0] like Cave Game
        for (int i = 0; i < 2; i++) {
            grass.textures.top[i] = grass.textures.bottom[i] = 0;
            grass.textures.north[i] = grass.textures.south[i] = 0;
            grass.textures.east[i] = grass.textures.west[i] = 0;
        }
        registry[BlockType::GRASS] = grass;

        BlockDefinition dirt;
        dirt.id = 2;
        dirt.name = "DIRT";
        dirt.solid = true;
        for (int i = 0; i < 2; i++) {
            dirt.textures.top[0] = dirt.textures.bottom[0] = 2;
            dirt.textures.north[0] = dirt.textures.south[0] = 2;
            dirt.textures.east[0] = dirt.textures.west[0] = 2;
            dirt.textures.top[1] = dirt.textures.bottom[1] = 0;
            dirt.textures.north[1] = dirt.textures.south[1] = 0;
            dirt.textures.east[1] = dirt.textures.west[1] = 0;
        }
        registry[BlockType::DIRT] = dirt;

        BlockDefinition stone;
        stone.id = 3;
        stone.name = "STONE";
        stone.solid = true;
        for (int i = 0; i < 2; i++) {
            stone.textures.top[0] = stone.textures.bottom[0] = 1;
            stone.textures.north[0] = stone.textures.south[0] = 1;
            stone.textures.east[0] = stone.textures.west[0] = 1;
            stone.textures.top[1] = stone.textures.bottom[1] = 0;
            stone.textures.north[1] = stone.textures.south[1] = 0;
            stone.textures.east[1] = stone.textures.west[1] = 0;
        }
        registry[BlockType::STONE] = stone;

        BlockDefinition sand;
        sand.id = 4;
        sand.name = "SAND";
        sand.solid = true;
        for (int i = 0; i < 2; i++) {
            sand.textures.top[0] = sand.textures.bottom[0] = 2;
            sand.textures.north[0] = sand.textures.south[0] = 2;
            sand.textures.east[0] = sand.textures.west[0] = 2;
            sand.textures.top[1] = sand.textures.bottom[1] = 1;
            sand.textures.north[1] = sand.textures.south[1] = 1;
            sand.textures.east[1] = sand.textures.west[1] = 1;
        }
        registry[BlockType::SAND] = sand;





        BlockDefinition grassSpreading;
        grassSpreading.id = 5;
        grassSpreading.name = "GRASS_SPREADING";
        grassSpreading.solid = true;
        // Top and bottom use grass texture, sides use grass side texture
        grassSpreading.textures.top[0] = 0; grassSpreading.textures.top[1] = 0;      // Grass top
        grassSpreading.textures.bottom[0] = 2; grassSpreading.textures.bottom[1] = 0; // Dirt
        grassSpreading.textures.north[0] = 3; grassSpreading.textures.north[1] = 0;   // Grass side
        grassSpreading.textures.south[0] = 3; grassSpreading.textures.south[1] = 0;   // Grass side
        grassSpreading.textures.east[0] = 3; grassSpreading.textures.east[1] = 0;    // Grass side
        grassSpreading.textures.west[0] = 3; grassSpreading.textures.west[1] = 0;    // Grass side
        registry[BlockType::GRASS_SPREADING] = grassSpreading;



















        initialized = true;
        std::cout << "Registered " << registry.size() << " blocks (hardcoded)" << std::endl;
        return true;
    }

    static const BlockDefinition* getDefinition(BlockType type) {
        if (!initialized) {
            std::cerr << "BlockRegistry not initialized!" << std::endl;
            return nullptr;
        }

        auto it = registry.find(type);
        if (it != registry.end()) {
            return &it->second;
        }
        return nullptr;
    }

    static void getTileCoords(BlockType type, int face, int& col, int& row) {
        const BlockDefinition* def = getDefinition(type);
        if (!def) {
            col = 0;
            row = 0;
            return;
        }

        // face: 0=top, 1=bottom, 2=right(+X/east), 3=left(-X/west), 4=front(+Z/north), 5=back(-Z/south)
        const int* coords;
        switch (face) {
        case 0: coords = def->textures.top; break;
        case 1: coords = def->textures.bottom; break;
        case 2: coords = def->textures.east; break;
        case 3: coords = def->textures.west; break;
        case 4: coords = def->textures.north; break;
        case 5: coords = def->textures.south; break;
        default: coords = def->textures.top; break;
        }

        col = coords[0];
        row = coords[1];
    }

    static bool isSolid(BlockType type) {
        const BlockDefinition* def = getDefinition(type);
        return def ? def->solid : false;
    }
};


#endif
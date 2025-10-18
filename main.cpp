#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <map>
#include <memory>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "FastNoiseLite.h"
#include "Camera.h"
#include "Shader.h"
#include "Block.h"
#include "Chunk.h"
#include "World.h"
#include "Raycast.h"
#include "Physics.h"
#include "Texture.h"
#include "Hotbar.h"
#include "BlockRegistry.h"
#include "BlockUpdater.h"







const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 30.0f, 0.0f));
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Global toggle to completely disable immediate-mode debug drawing
bool gDisableImmediateDebug = false;

bool leftMousePressed = false;
bool rightMousePressed = false;
float blockBreakCooldown = 0.0f;
float blockPlaceCooldown = 0.0f;
const float INTERACTION_COOLDOWN = 0.15f;

BlockType currentBlockType = BlockType::STONE;
bool showAtlasPreview = false;

void drawCrosshair() {
    // Temporarily unbind any GLSL shader so fixed-function matrices/attributes are used
    GLint prevProgram = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
    glUseProgram(0);

    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    // Small centered crosshair similar to Minecraft
    float cx = WINDOW_WIDTH * 0.5f;
    float cy = WINDOW_HEIGHT * 0.5f;
    float size = 4.0f; // half-length of crosshair arms
    glLineWidth(1.5f);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex2f(cx - size, cy);
    glVertex2f(cx + size, cy);
    glVertex2f(cx, cy - size);
    glVertex2f(cx, cy + size);
    glEnd();

    // Small center dot
    glPointSize(4.0f);
    glBegin(GL_POINTS);
    glVertex2f(cx, cy);
    glEnd();
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    // Restore previous GLSL program
    glUseProgram(prevProgram);
}




void drawDebugBox(glm::vec3 position, glm::vec3 size, glm::vec3 color) {
    if (gDisableImmediateDebug) return;
    // Keep depth testing enabled so the debug box is occluded by world geometry
    // but disable face culling for wireframe visibility
    bool prevCull = glIsEnabled(GL_CULL_FACE);
    if (prevCull) glDisable(GL_CULL_FACE);
    // Temporarily unbind GLSL shader so fixed-function matrices/attributes work for immediate-mode draw
    GLint prevProgram = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
    glUseProgram(0);

    // Log draw calls so we can trace unexpected persistent debug geometry
    std::cout << "[DEBUG] drawDebugBox called at: (" << position.x << ", " << position.y << ", " << position.z << ")"
              << " size: (" << size.x << ", " << size.y << ", " << size.z << ")"
              << " color: (" << color.r << ", " << color.g << ", " << color.b << ")" << std::endl;
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    
    glLineWidth(2.0f);
    glColor3f(color.r, color.g, color.b);
    
    // Draw wireframe box
    glBegin(GL_LINES);
    // Bottom face
    glVertex3f(position.x, position.y, position.z);
    glVertex3f(position.x + size.x, position.y, position.z);
    
    glVertex3f(position.x + size.x, position.y, position.z);
    glVertex3f(position.x + size.x, position.y, position.z + size.z);
    
    glVertex3f(position.x + size.x, position.y, position.z + size.z);
    glVertex3f(position.x, position.y, position.z + size.z);
    
    glVertex3f(position.x, position.y, position.z + size.z);
    glVertex3f(position.x, position.y, position.z);
    
    // Top face
    glVertex3f(position.x, position.y + size.y, position.z);
    glVertex3f(position.x + size.x, position.y + size.y, position.z);
    
    glVertex3f(position.x + size.x, position.y + size.y, position.z);
    glVertex3f(position.x + size.x, position.y + size.y, position.z + size.z);
    
    glVertex3f(position.x + size.x, position.y + size.y, position.z + size.z);
    glVertex3f(position.x, position.y + size.y, position.z + size.z);
    
    glVertex3f(position.x, position.y + size.y, position.z + size.z);
    glVertex3f(position.x, position.y + size.y, position.z);
    
    // Vertical lines
    glVertex3f(position.x, position.y, position.z);
    glVertex3f(position.x, position.y + size.y, position.z);
    
    glVertex3f(position.x + size.x, position.y, position.z);
    glVertex3f(position.x + size.x, position.y + size.y, position.z);
    
    glVertex3f(position.x + size.x, position.y, position.z + size.z);
    glVertex3f(position.x + size.x, position.y + size.y, position.z + size.z);
    
    glVertex3f(position.x, position.y, position.z + size.z);
    glVertex3f(position.x, position.y + size.y, position.z + size.z);
    glEnd();
    
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    // Restore cull state
    if (prevCull) glEnable(GL_CULL_FACE);
    // Restore previous GLSL program
    glUseProgram(prevProgram);
}











int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    // Use compatibility profile so immediate-mode helper drawing (glBegin/glMatrixMode)
    // used for UI/debug renders works across drivers.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window* window = SDL_CreateWindow(
        "Voxel Engine - Physics & Collision",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "Failed to create window: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    glewExperimental = GL_TRUE;
    glewInit();

    SDL_GL_SetSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    
    SDL_SetRelativeMouseMode(SDL_TRUE);

    std::cout << "=== VOXEL ENGINE - PHYSICS & COLLISION ===" << std::endl;
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "\nControls:" << std::endl;
    std::cout << "  WASD         - Move" << std::endl;
    std::cout << "  Space        - Jump (Walk mode) / Up (Fly mode)" << std::endl;
    std::cout << "  Shift        - Down (Fly mode only)" << std::endl;
    std::cout << "  Mouse        - Look" << std::endl;
    std::cout << "  Left Click   - Break Block" << std::endl;
    std::cout << "  Right Click  - Place Block" << std::endl;
    std::cout << "  1-4 Keys     - Select block type" << std::endl;
    std::cout << "  F            - Toggle Fly/Walk mode" << std::endl;
    std::cout << "  G            - Toggle debug collision box" << std::endl;
    std::cout << "  ESC          - Exit" << std::endl;
    std::cout << "\nGenerating initial world..." << std::endl;

    // Load shaders from runtime "shaders" directory copied into the binary folder by CMake
    Shader shader("shaders/basic.vert", "shaders/basic.frag");

    // Initialize global texture atlas
    gAtlas = new TextureAtlas();

    // Try multiple paths for terrain.png
    std::vector<std::string> atlasPaths = {
        "assets/textures/terrain.png",
        "terrain.png",
        "../terrain.png",
        "shaders/terrain.png",
        "build/Release/terrain.png",
        "../build/Release/terrain.png",
        "Release/terrain.png"
    };

bool atlasLoaded = false;
for (const auto& path : atlasPaths) {
    if (gAtlas->loadFromFile(path)) {
        atlasLoaded = true;
        break;
    }
}

if (!atlasLoaded) {
    std::cerr << "ERROR: Could not load terrain.png from any path!" << std::endl;
    std::cerr << "Please ensure terrain.png is in one of these locations:" << std::endl;
    for (const auto& path : atlasPaths) {
        std::cerr << "  - " << path << std::endl;
    }
    return -1;
}


// Load block definitions
std::cout << "Loading block definitions..." << std::endl;
std::vector<std::string> blockDefPaths = {
    "blocks.json",
    "assets/blocks.json",
    "../assets/blocks.json",
    "build/Release/blocks.json",
    "Release/blocks.json"
};

bool blocksLoaded = false;
for (const auto& path : blockDefPaths) {
    std::cout << "  Trying: " << path << std::endl;
    if (BlockRegistry::loadFromFile(path)) {
        blocksLoaded = true;
        std::cout << "  Success!" << std::endl;
        break;
    }
}

if (!blocksLoaded) {
    std::cerr << "ERROR: Could not load blocks.json!" << std::endl;
    std::cerr << "Terrain will not generate properly." << std::endl;
    return -1;  // Exit if blocks can't load
}


// Bind atlas to shader
shader.use();
glActiveTexture(GL_TEXTURE0);
glBindTexture(GL_TEXTURE_2D, gAtlas->textureID);
shader.setInt("texAtlas", 0);

        // Create and load hotbar
        Hotbar hotbar(WINDOW_WIDTH, WINDOW_HEIGHT);

        // Try multiple paths for hotbar textures
        bool hotbarLoaded = false;
        std::vector<std::string> hotbarPaths = {
            "UI/hotbar.png",
            "build/Release/UI/hotbar.png",
            "Release/UI/hotbar.png",
            "../UI/hotbar.png"
        };
        std::vector<std::string> highlightPaths = {
            "UI/hotbar_highlight.png",
            "build/Release/UI/hotbar_highlight.png",
            "Release/UI/hotbar_highlight.png",
            "../UI/hotbar_highlight.png"
        };

for (size_t i = 0; i < hotbarPaths.size(); i++) {
    if (hotbar.loadTextures(hotbarPaths[i], highlightPaths[i])) {
        hotbarLoaded = true;
        break;
    }
}

if (!hotbarLoaded) {
    std::cerr << "Warning: Failed to load hotbar textures from all paths" << std::endl;
}    
        

        // Generate 3D block icons for hotbar
    std::cout << "Generating 3D block icons for hotbar..." << std::endl;
    hotbar.generate3DBlockIcons(shader);
    std::cout << "3D block icons generated!" << std::endl;







    World world(12345, 8);


    // Create block updater for grass spreading
    BlockUpdater blockUpdater(&world);
    
    auto startTime = SDL_GetTicks();
    world.generateInitialChunks(camera.position);
    auto endTime = SDL_GetTicks();
    
    // Find ground level at spawn and place player on top
    int spawnX = (int)camera.position.x;
    int spawnZ = (int)camera.position.z;
    int groundY = 0;
    
    // Search downward for ground (check full height now)
    for (int y = CHUNK_HEIGHT - 1; y >= 0; y--) {  // Changed
        Block* block = world.getBlock(spawnX, y, spawnZ);
        if (block && block->isSolid()) {
            groundY = y + 1; // Stand on top of the block
            break;
        }
    }
    
    // Position player's feet on the ground
    camera.position = glm::vec3(spawnX + 0.5f, groundY, spawnZ + 0.5f);
    camera.noclip = false; // Start in walking mode
    
    std::cout << "\n=== WORLD READY ===" << std::endl;
    std::cout << "  Generation time: " << (endTime - startTime) << "ms" << std::endl;
    std::cout << "  Spawn position: (" << (int)camera.position.x << ", " 
              << (int)camera.position.y << ", " << (int)camera.position.z << ")" << std::endl;
    std::cout << "  Mode: Walking (Press F to toggle fly mode)" << std::endl;
    std::cout << "\nYou can now walk on blocks and jump!\n" << std::endl;

    bool running = true;
    SDL_Event event;
    int frameCount = 0;
    float fpsTimer = 0.0f;
    bool jumpPressed = false;

    // Sprint double-tap tracking
    float lastWPressTime = -1.0f;
    const float doubleTapWindow = 0.25f; // seconds
    bool showDebugBox = false;

    while (running) {
        float currentFrame = SDL_GetTicks() / 1000.0f;
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        
        if (blockBreakCooldown > 0) blockBreakCooldown -= deltaTime;
        if (blockPlaceCooldown > 0) blockPlaceCooldown -= deltaTime;
        
        frameCount++;
        fpsTimer += deltaTime;
        
        if (fpsTimer >= 1.0f) {
            std::cout << "FPS: " << frameCount 
                      << " | Chunks: " << world.chunks.size()
                      << " | Mode: " << (camera.noclip ? "Flying" : "Walking")
                      << " | Ground: " << (camera.onGround ? "Yes" : "No")
                      << std::endl;
            frameCount = 0;
            fpsTimer = 0.0f;
        }

        // Events
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (event.key.keysym.sym == SDLK_f) {
                    camera.toggleNoclip();
                    std::cout << "Mode: " << (camera.noclip ? "FLYING" : "WALKING") << std::endl;
                }
                if (event.key.keysym.sym == SDLK_g) {
                    showDebugBox = !showDebugBox;
                    std::cout << "Debug box: " << (showDebugBox ? "ON" : "OFF") << std::endl;
                }
                if (event.key.keysym.sym == SDLK_t) {
                    showAtlasPreview = !showAtlasPreview;
                    std::cout << "Atlas preview: " << (showAtlasPreview ? "ON" : "OFF") << std::endl;
                }
                
                // Hotbar slot selection (1-9 keys)
                if (event.key.keysym.sym == SDLK_1) { 
                    hotbar.selectSlot(0);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_2) { 
                    hotbar.selectSlot(1);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_3) { 
                    hotbar.selectSlot(2);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_4) { 
                    hotbar.selectSlot(3);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_5) { 
                    hotbar.selectSlot(4);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_6) { 
                    hotbar.selectSlot(5);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_7) { 
                    hotbar.selectSlot(6);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_8) { 
                    hotbar.selectSlot(7);
                    currentBlockType = hotbar.getSelectedBlock();
                }
                if (event.key.keysym.sym == SDLK_9) { 
                    hotbar.selectSlot(8);
                    currentBlockType = hotbar.getSelectedBlock();
                }
            }



                // Mouse wheel for hotbar (INSIDE the event loop, AFTER KEYDOWN handling)
            if (event.type == SDL_MOUSEWHEEL) {
                if (event.wheel.y > 0) { // Scroll up
                    int newSlot = hotbar.selectedSlot - 1;
                    if (newSlot < 0) newSlot = Hotbar::SLOT_COUNT - 1;
                    hotbar.selectSlot(newSlot);
                    currentBlockType = hotbar.getSelectedBlock();
                } else if (event.wheel.y < 0) { // Scroll down
                    int newSlot = (hotbar.selectedSlot + 1) % Hotbar::SLOT_COUNT;
                    hotbar.selectSlot(newSlot);
                    currentBlockType = hotbar.getSelectedBlock();
                }
            }
























            if (event.type == SDL_MOUSEMOTION) {
                // Slightly increased sensitivity for Minecraft-like feel
                camera.mouseSensitivity = 0.12f;
                camera.processMouseMovement((float)event.motion.xrel, (float)-event.motion.yrel);
            }
            if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) leftMousePressed = true;
                if (event.button.button == SDL_BUTTON_RIGHT) rightMousePressed = true;
            }
            if (event.type == SDL_MOUSEBUTTONUP) {
                if (event.button.button == SDL_BUTTON_LEFT) leftMousePressed = false;
                if (event.button.button == SDL_BUTTON_RIGHT) rightMousePressed = false;
            }
        }










        // Keyboard input (declare keystate here so it's in scope)
        const Uint8* keystate = SDL_GetKeyboardState(NULL);
        jumpPressed = keystate[SDL_SCANCODE_SPACE];
        // Sprint: double-tap W to toggle sprint, or hold left Ctrl to walk faster
        bool wPressed = keystate[SDL_SCANCODE_W];
        bool sprintKey = keystate[SDL_SCANCODE_LCTRL];
        // Detect double-tap W
        float now = SDL_GetTicks() / 1000.0f;
        static bool wPrev = false;
        if (wPressed && !wPrev) {
            if (lastWPressTime < 0.0f || now - lastWPressTime > doubleTapWindow) {
                lastWPressTime = now;
            } else {
                // Double tap detected
                camera.sprinting = !camera.sprinting;
                lastWPressTime = -1.0f;
            }
        }
        wPrev = wPressed;
        // Holding Ctrl forces sprint while held
        if (sprintKey) camera.sprinting = true;
        else if (!wPressed) camera.sprinting = false; // stop sprint when not moving forward (like Minecraft)

        // Sneak with left shift
        camera.sneaking = keystate[SDL_SCANCODE_LSHIFT];
        
    // Build combined movement input to avoid diagonal speed boost
    glm::vec3 movementInput(0.0f);
    if (keystate[SDL_SCANCODE_W]) movementInput += camera.getMovementDirection(0);
    if (keystate[SDL_SCANCODE_S]) movementInput += camera.getMovementDirection(1);
    if (keystate[SDL_SCANCODE_A]) movementInput += camera.getMovementDirection(2);
    if (keystate[SDL_SCANCODE_D]) movementInput += camera.getMovementDirection(3);
    camera.applyMovementInput(movementInput, deltaTime);
        
        if (camera.noclip) {
            if (keystate[SDL_SCANCODE_SPACE]) camera.processKeyboard(4, deltaTime);
            if (keystate[SDL_SCANCODE_LSHIFT]) camera.processKeyboard(5, deltaTime);
        }

        // Physics update (only when not in noclip)
        if (!camera.noclip) {
            // Apply gravity
            camera.velocity.y -= Physics::GRAVITY * deltaTime;
            
            // Clamp to terminal velocity
            if (camera.velocity.y < -Physics::TERMINAL_VELOCITY) {
                camera.velocity.y = -Physics::TERMINAL_VELOCITY;
            }
            
            // Update coyote time / jump buffer
            const float COYOTE_MAX = 0.16f; // allow jump shortly after leaving ground
            const float JUMP_BUFFER_MAX = 0.12f; // buffer jump input slightly before landing
            // Update timers: if on ground, reset coyote; otherwise count down
            if (camera.onGround) {
                camera.coyoteTime = COYOTE_MAX;
            } else {
                camera.coyoteTime = std::max(0.0f, camera.coyoteTime - deltaTime);
            }
            // Jump buffering: if space pressed, set buffer; else count down
            if (jumpPressed) camera.jumpBufferTime = JUMP_BUFFER_MAX;
            else camera.jumpBufferTime = std::max(0.0f, camera.jumpBufferTime - deltaTime);

            // If buffer exists and we can jump, perform jump
            if (camera.jumpBufferTime > 0.0f && (camera.onGround || camera.coyoteTime > 0.0f)) {
                camera.processKeyboard(0, 0.0f, true); // direction irrelevant, deltaTime=0 triggers jump
            }

            // Move with collision
            glm::vec3 oldPos = camera.position;
            camera.position = Physics::moveWithCollision(world, camera.position, camera.velocity, deltaTime);
            
            // Check if we hit something vertically
            if (oldPos.y == camera.position.y && camera.velocity.y < 0) {
                camera.velocity.y = 0;
            }
            
            // Check if on ground
            camera.onGround = Physics::isOnGround(world, camera.position);
        }

        // Block interaction
        glm::vec3 eyePos = camera.position + glm::vec3(0, Physics::PLAYER_EYE_HEIGHT, 0);
        RaycastHit hit = Raycast::castRay(world, eyePos, camera.front, 10.0f);
        
        if (hit.hit) {
            if (leftMousePressed && blockBreakCooldown <= 0) {
                world.breakBlock(hit.blockPos.x, hit.blockPos.y, hit.blockPos.z);
                blockBreakCooldown = INTERACTION_COOLDOWN;
            }
            
            if (rightMousePressed && blockPlaceCooldown <= 0) {
                AABB playerBox(camera.position - glm::vec3(Physics::PLAYER_WIDTH/2, 0, Physics::PLAYER_WIDTH/2),
                              glm::vec3(Physics::PLAYER_WIDTH, Physics::PLAYER_HEIGHT, Physics::PLAYER_WIDTH));
                AABB placeBox(glm::vec3(hit.placePos), glm::vec3(1, 1, 1));
                
                if (!playerBox.intersects(placeBox)) {
                    world.placeBlock(hit.placePos.x, hit.placePos.y, hit.placePos.z, currentBlockType);
                    blockPlaceCooldown = INTERACTION_COOLDOWN;
                }
            }
        }

        // Update chunks
        world.updateChunksAroundPlayer(camera.position);

        // Update blocks (grass spreading, etc.)
        blockUpdater.update(deltaTime);


        // Render
        glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        // IMPORTANT: Bind atlas texture every frame
        if (gAtlas && gAtlas->isValid()) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gAtlas->textureID);
            shader.setInt("texAtlas", 0);
        }


        glm::vec3 viewPos = camera.position + glm::vec3(0, Physics::PLAYER_EYE_HEIGHT, 0);
        glm::mat4 view = glm::lookAt(viewPos, viewPos + camera.front, camera.up);
        // Use 70 degrees FOV to match Minecraft's default view
    glm::mat4 projection = glm::perspective(glm::radians(70.0f), 
                                                (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 
                                                0.1f, 1000.0f);
                                                
        // Debug: Print camera info every 60 frames
        static int frameCounter = 0;
        if (frameCounter++ % 60 == 0) {
            std::cout << "Camera pos: " << camera.position.x << "," << camera.position.y 
                      << "," << camera.position.z << " front: " << camera.front.x 
                      << "," << camera.front.y << "," << camera.front.z 
                      << " chunks: " << world.chunks.size() << std::endl;
        }

        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

    // Disable face culling temporarily to diagnose invisible terrain issues
    glDisable(GL_CULL_FACE);
    world.render(shader);
    // Re-enable culling if you prefer it on
    // glEnable(GL_CULL_FACE);

    // Atlas preview overlay (toggle with 'T') - draws first 16 tiles
if (showAtlasPreview && gAtlas && gAtlas->isValid()) {
    int cols = 4, rows = 4;
    int tilePx = 48;
    GLint prevProgram = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gAtlas->textureID);

    int startX = 10;
    int startY = 10;
    int ti = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (ti >= (gAtlas->tilesPerRow * gAtlas->tilesPerColumn)) break;
            glm::vec4 uv = gAtlas->getTileUVByIndex(ti);
            int x = startX + c * (tilePx + 4);
            int y = startY + r * (tilePx + 4);
            glBegin(GL_QUADS);
            glTexCoord2f(uv.x, uv.y); glVertex2f((float)x, (float)y);
            glTexCoord2f(uv.z, uv.y); glVertex2f((float)(x + tilePx), (float)y);
            glTexCoord2f(uv.z, uv.w); glVertex2f((float)(x + tilePx), (float)(y + tilePx));
            glTexCoord2f(uv.x, uv.w); glVertex2f((float)x, (float)(y + tilePx));
            glEnd();
            ++ti;
        }
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glUseProgram(prevProgram);
}
        
        // Draw debug collision box if enabled and not in noclip (avoid floating debug box while flying)
        if (showDebugBox && !camera.noclip && !gDisableImmediateDebug) {
            glm::vec3 boxMin = camera.position - glm::vec3(Physics::PLAYER_WIDTH/2, 0, Physics::PLAYER_WIDTH/2);
            glm::vec3 boxCenter = boxMin + glm::vec3(Physics::PLAYER_WIDTH/2, Physics::PLAYER_HEIGHT/2, Physics::PLAYER_WIDTH/2);
            // Guard: if the debug box center is within 1.0 unit of the camera, skip it to avoid drawing at eye position
            float distToCamera = glm::length(boxCenter - camera.position);
            if (distToCamera < 1.0f) {
                std::cout << "[DEBUG] Skipping drawDebugBox because it is too close to the camera (dist=" << distToCamera << ")" << std::endl;
            } else {
                drawDebugBox(boxMin, glm::vec3(Physics::PLAYER_WIDTH, Physics::PLAYER_HEIGHT, Physics::PLAYER_WIDTH), 
                            glm::vec3(1.0f, 0.0f, 0.0f));
            }
        }
        
        drawCrosshair();

        hotbar.render();

        SDL_GL_SwapWindow(window);
    }

     // Cleanup
    world.cleanup();
    hotbar.cleanup();
    
    if (gAtlas) {
        delete gAtlas;
        gAtlas = nullptr;
    }
    
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
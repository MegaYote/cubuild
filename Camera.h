#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include "Physics.h"

class Camera {
public:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;
    
    float yaw;
    float pitch;
    float mouseSensitivity;
    float zoom;
    // Minecraft-like control flags
    bool sprinting;
    bool sneaking;
    // Coyote time and jump buffering
    float coyoteTime; // seconds remaining to allow jump after leaving ground
    float jumpBufferTime; // seconds remaining to buffer jump input
    
    // Physics properties
    glm::vec3 velocity;
    bool onGround;
    bool noclip; // Toggle between creative flight and physics
    
    // Movement speeds
    float walkSpeed;
    float flySpeed;
    // Movement acceleration constants (tunable)
    float groundAccel = 50.0f; // max change in velocity per second on ground
    float airAccel = 10.0f;    // max change in velocity per second in air
    float groundDecel = 40.0f; // deceleration toward zero when no input
    float airDecel = 2.0f;

    Camera(glm::vec3 startPosition = glm::vec3(0.0f, 0.0f, 3.0f),
           glm::vec3 startUp = glm::vec3(0.0f, 1.0f, 0.0f),
           float startYaw = -90.0f,
           float startPitch = 0.0f)
        : front(glm::vec3(0.0f, 0.0f, -1.0f)),
          mouseSensitivity(0.1f),
          zoom(1.0f),
          sprinting(false),
          sneaking(false),
          coyoteTime(0.0f),
          jumpBufferTime(0.0f),
          velocity(0.0f),
          onGround(false),
          noclip(false),
        walkSpeed(6.25f),    // Ground movement speed (reduced to 25% of previous)
        flySpeed(10.0f)      // Creative flight speed (reduced to 25% of previous)
    {
        position = startPosition;
        worldUp = startUp;
        yaw = startYaw;
        pitch = startPitch;
        updateCameraVectors();
    }

    glm::mat4 getViewMatrix() {
        return glm::lookAt(position, position + front, up);
    }
    
    glm::vec3 getMovementDirection(int direction) {
        glm::vec3 moveDir(0.0f);
        
        if (noclip) {
            // Creative flight - can move in any direction including up/down
            if (direction == 0) moveDir = front;           // Forward
            if (direction == 1) moveDir = -front;          // Backward
            if (direction == 2) moveDir = -right;          // Left
            if (direction == 3) moveDir = right;           // Right
            if (direction == 4) moveDir = worldUp;         // Up
            if (direction == 5) moveDir = -worldUp;        // Down
        } else {
            // Walking mode - movement only on horizontal plane
            glm::vec3 flatFront = glm::vec3(front.x, 0.0f, front.z);
            glm::vec3 flatRight = glm::vec3(right.x, 0.0f, right.z);
            // Guard against near-zero vectors (e.g., extreme pitch)
            if (glm::length(flatFront) < 1e-6f) {
                flatFront = glm::vec3(cos(glm::radians(yaw)), 0.0f, sin(glm::radians(yaw)));
            }
            if (glm::length(flatRight) < 1e-6f) {
                flatRight = glm::normalize(glm::cross(flatFront, worldUp));
            }
            flatFront = glm::normalize(flatFront);
            flatRight = glm::normalize(flatRight);
            
            if (direction == 0) moveDir = flatFront;       // Forward
            if (direction == 1) moveDir = -flatFront;      // Backward
            if (direction == 2) moveDir = -flatRight;      // Left
            if (direction == 3) moveDir = flatRight;       // Right
            // direction 4 (jump) is handled separately
            // direction 5 (crouch) could be added later
        }
        
        return moveDir;
    }

    void processKeyboard(int direction, float deltaTime, bool jump = false) {
        float speed = noclip ? flySpeed : walkSpeed;
        // Apply sprint modifier
        if (sprinting && !noclip) speed *= 1.3f; // Minecraft-ish sprint multiplier
        // Apply sneaking/tiptoe modifier
        if (sneaking && !noclip) speed *= 0.3f;
        glm::vec3 moveDir = getMovementDirection(direction);
        
        if (noclip) {
            // Creative flight - direct movement
            position += moveDir * speed * deltaTime;
        } else {
            // Walking mode - add acceleration
            if (direction <= 3) { // Horizontal movement
                // Apply stronger initial acceleration for more responsive movement
                velocity.x += moveDir.x * speed * 8.0f * deltaTime;
                velocity.z += moveDir.z * speed * 8.0f * deltaTime;
            }
        }
        
        // Handle jumping (in walking mode) - use jump buffer & coyote time
        if (!noclip) {
            // Decrease timers elsewhere (callers should update these)
            if (jump && (onGround || coyoteTime > 0.0f || jumpBufferTime > 0.0f)) {
                velocity.y = Physics::JUMP_VELOCITY; // use Physics constant for consistency
                onGround = false;
                coyoteTime = 0.0f;
                jumpBufferTime = 0.0f;
            }
        }
    }

    void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) {
        xoffset *= mouseSensitivity;
        yoffset *= mouseSensitivity;

        yaw += xoffset;
        pitch += yoffset;

        if (constrainPitch) {
            if (pitch > 89.0f)
                pitch = 89.0f;
            if (pitch < -89.0f)
                pitch = -89.0f;
        }

        updateCameraVectors();
    }

    // Apply a combined movement input vector (sum of forward/back/left/right directions)
    // inputDir is expected to be in world-space directions (e.g., from getMovementDirection)
    void applyMovementInput(const glm::vec3& inputDir, float deltaTime) {
        if (noclip) {
            float speed = flySpeed;
            if (sprinting && !noclip) speed *= 1.3f;
            if (sneaking && !noclip) speed *= 0.3f;
            // Normalize input to avoid diagonal speed boost in noclip as well
            glm::vec3 dir = inputDir;
            if (glm::length(dir) > 0.0001f) dir = glm::normalize(dir);
            position += dir * speed * deltaTime;
            return;
        }

        // Walking mode: only horizontal movement
        glm::vec3 horizontal(inputDir.x, 0.0f, inputDir.z);
        float inputLen = glm::length(horizontal);
        float speed = walkSpeed;
        if (sprinting) speed *= 1.3f;
        if (sneaking) speed *= 0.3f;

        glm::vec2 currentVel = glm::vec2(velocity.x, velocity.z);

        if (inputLen > 1e-6f) {
            glm::vec3 dir3 = horizontal / inputLen; // normalized direction
            glm::vec2 desired = glm::vec2(dir3.x, dir3.z) * speed;
            // Choose acceleration based on ground/air
            float accel = onGround ? groundAccel : airAccel;
            // Compute change needed
            glm::vec2 delta = desired - currentVel;
            float maxChange = accel * deltaTime;
            float deltaLen = glm::length(delta);
            if (deltaLen > maxChange && deltaLen > 0.0f) {
                delta = delta * (maxChange / deltaLen);
            }
            currentVel += delta;
        } else {
            // No input: decelerate toward zero
            float decel = onGround ? groundDecel : airDecel;
            float maxChange = decel * deltaTime;
            float velLen = glm::length(currentVel);
            if (velLen > 0.0f) {
                glm::vec2 decelVec = -currentVel / velLen * std::min(maxChange, velLen);
                currentVel += decelVec;
            }
        }

        // Apply back to velocity
        velocity.x = currentVel.x;
        velocity.z = currentVel.y;
    }
    
    void toggleNoclip() {
        noclip = !noclip;
        if (noclip) {
            velocity = glm::vec3(0.0f); // Stop physics when entering noclip
        }
    }

    private:
    void updateCameraVectors() {
        glm::vec3 newFront;
        newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        newFront.y = sin(glm::radians(pitch));
        newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(newFront);
        
        right = glm::normalize(glm::cross(front, worldUp));
        up = glm::normalize(glm::cross(right, front));
    }
};

#endif
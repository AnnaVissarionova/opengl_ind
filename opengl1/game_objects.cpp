#include "game_objects.h"

void Airship::update(float deltaTime, bool forward, bool backward, bool left, bool right,
                     bool up, bool down, bool pitchUp, bool pitchDown, float fieldSize) {
    float moveSpeed = speed * deltaTime;
    float turnSpeed = 2.0f * deltaTime;
    float pSpeed = 1.5f * deltaTime;
    
    if (forward) {
        position = position + getForward() * moveSpeed;
    }
    if (backward) {
        position = position - getForward() * moveSpeed;
    }
    if (left) {
        yaw += turnSpeed;
    }
    if (right) {
        yaw -= turnSpeed;
    }
    if (up) {
        position.y += moveSpeed;
    }
    if (down) {
        position.y -= moveSpeed;
    }
    if (pitchDown) {
        pitch -= pSpeed;
    }
    if (pitchUp) {
        pitch += pSpeed;
    }
    
    // Clamp pitch
    if (pitch > (float)M_PI / 6.0f) pitch = (float)M_PI / 6.0f;
    if (pitch < -(float)M_PI / 6.0f) pitch = -(float)M_PI / 6.0f;
    
    // Clamp height - минимум 5 (выше земли), максимум 80
    if (position.y < 5.0f) position.y = 5.0f;
    if (position.y > 80.0f) position.y = 80.0f;
    
    // Keep within field bounds
    if (position.x > fieldSize) position.x = fieldSize;
    if (position.x < -fieldSize) position.x = -fieldSize;
    if (position.z > fieldSize) position.z = fieldSize;
    if (position.z < -fieldSize) position.z = -fieldSize;
}

#pragma once

#include <array>

enum class ControlMode {
    Object,
    Camera,
    Light,
    Texture
};

struct Transform {
    float position[3]{};
    float rotation[3]{};
    float scale[3]{1.0f, 1.0f, 1.0f};
    bool mirrorX = false;
    bool mirrorY = false;
};

struct Camera {
    float yaw = 0.0f;       
    float pitch = 0.0f;    
    float distance = 17.0f;  
    float target[3]{};
};

struct TextureTransform {
    float offset[2]{};
    float rotation = 0.0f;
    float scale = 1.0f;
};

struct SceneState {
    std::array<Transform, 4> objects;
    Camera camera;
    TextureTransform texture;
    float pointLight[4]{4.0f, 3.0f, 10.0f, 1.0f};  
    int selectedObject = 0;
    ControlMode mode = ControlMode::Object;
};

extern SceneState scene;


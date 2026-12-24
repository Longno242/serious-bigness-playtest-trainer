#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "il2cpp/types.hpp"

// Thin wrappers over common UnityEngine APIs. Main thread only, like all game calls.
// Everything returns a safe default if the game strips the method.
namespace il2cpp_base::unity {

struct Vector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Quaternion {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

inline bool operator==(Vector3 a, Vector3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
inline Vector3 operator+(Vector3 a, Vector3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vector3 operator-(Vector3 a, Vector3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vector3 operator*(Vector3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline float length(Vector3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float distance(Vector3 a, Vector3 b) { return length(a - b); }
inline Vector3 normalize(Vector3 v) {
    const float len = length(v);
    return len > 0.0001f ? v * (1.0f / len) : Vector3{};
}
inline bool operator==(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }
inline Color operator*(Color c, float s) { return { c.r * s, c.g * s, c.b * s, c.a }; }

void init();

// Objects
std::vector<void*> find_objects(il2cpp::Class* klass);
std::string name(void* object);
void* transform(void* component);
void* game_object(void* component);

// Transform
Vector3 position(void* transform);
void set_position(void* transform, Vector3 position);
Vector3 forward(void* transform);
Vector3 right(void* transform);
Vector3 up(void* transform);
Quaternion rotation(void* transform);
void set_rotation(void* transform, Quaternion rotation);

// Camera
void* main_camera();
float field_of_view(void* camera);
void set_field_of_view(void* camera, float fov);
// Pixel position with a bottom-left origin; z is the depth in front of the camera.
bool world_to_screen(void* camera, Vector3 world, Vector3& screen);

// Screen, application, quality
int screen_width();
int screen_height();
std::string product_name();
std::string unity_version();
int target_frame_rate();
void set_target_frame_rate(int fps);
int vsync_count();
void set_vsync_count(int count);

// Time and physics
float time_scale();
void set_time_scale(float scale);
float unscaled_delta_time();
float delta_time();
Vector3 gravity();
void set_gravity(Vector3 gravity);

// Rigidbody / collider
Vector3 linear_velocity(void* rigidbody);
void set_linear_velocity(void* rigidbody, Vector3 velocity);
bool is_kinematic(void* rigidbody);
void set_kinematic(void* rigidbody, bool kinematic);
void set_detect_collisions(void* rigidbody, bool detect);
bool use_gravity(void* rigidbody);
void set_use_gravity(void* rigidbody, bool enabled);
bool collider_enabled(void* collider);
void set_collider_enabled(void* collider, bool enabled);

// Rendering
bool fog();
void set_fog(bool enabled);
Color ambient_sky();
void set_ambient_sky(Color color);
Color ambient_equator();
void set_ambient_equator(Color color);
Color ambient_ground();
void set_ambient_ground(Color color);

} // namespace il2cpp_base::unity

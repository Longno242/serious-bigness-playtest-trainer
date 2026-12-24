#pragma once

#include <cstdint>
#include <string>

#include "game/offsets.hpp"
#include "il2cpp/types.hpp"
#include "unity/unity.hpp"

// Dump-backed accessors for Serious Bigness Playtest. Bind members by dump offset/RVA,
// and re-read live objects every frame so scene changes cannot leave dangling work.
namespace il2cpp_base::game {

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

struct Status {
    bool il2cpp_ready = false;
    bool classes_ready = false;
    bool player_found = false;
    bool game_manager_found = false;
    std::string product;
    std::string unity_version;
    std::string detail;
};

void install();
void update();
void shutdown();

Status status();

bool alive(void* object);
bool managed(void* object);

il2cpp::Class* klass(const char* image, const char* name, const char* namespaze);
il2cpp::Method* method(il2cpp::Class* type, const char* name, int args);
il2cpp::Method* method_at(il2cpp::Class* type, std::uint64_t rva, int args = -1);
il2cpp::Field* field(il2cpp::Class* type, const char* name);
void* native(std::uint64_t rva);

void* local_controller();
void* local_character();
void* local_motor();
void* local_camera();
void* local_transform();
void* party_growth();
void* own_growth();
void* game_manager();
void* progression();
void* pickup_system();
void* world_scale();
void* time_system();
void* screen_shake();
void* atmosphere();
void* player_config();
void* jump_config();
void* default_movement();
void* recoil_settings();
void* ragdoll_settings();
void* orbit_config();

void* read_ref(void* object, std::size_t offset);
bool read_bool(void* object, std::size_t offset, bool fallback = false);
int read_int(void* object, std::size_t offset, int fallback = 0);
float read_float(void* object, std::size_t offset, float fallback = 0.0f);
bool write_bool(void* object, std::size_t offset, bool value);
bool write_int(void* object, std::size_t offset, int value);
bool write_float(void* object, std::size_t offset, float value);

void* read_ref(void* object, il2cpp::Field* member);
bool read_bool(void* object, il2cpp::Field* member, bool fallback = false);
int read_int(void* object, il2cpp::Field* member, int fallback = 0);
float read_float(void* object, il2cpp::Field* member, float fallback = 0.0f);
bool write_bool(void* object, il2cpp::Field* member, bool value);
bool write_int(void* object, il2cpp::Field* member, int value);
bool write_float(void* object, il2cpp::Field* member, float value);

void* invoke(il2cpp::Method* method, void* instance, void** args = nullptr);
bool invoke_bool(il2cpp::Method* method, void* instance, bool fallback = false);
int invoke_int(il2cpp::Method* method, void* instance, int fallback = 0);
float invoke_float(il2cpp::Method* method, void* instance, float fallback = 0.0f);

void* singleton(il2cpp::Class* type);
void* new_object(il2cpp::Class* type);

unity::Vector3 player_position();
Quaternion player_rotation();
bool teleport_player(unity::Vector3 position, Quaternion rotation);

} // namespace il2cpp_base::game

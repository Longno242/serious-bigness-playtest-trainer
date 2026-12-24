#include "unity/unity.hpp"

#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "il2cpp/helpers.hpp"

namespace il2cpp_base::unity {
namespace {

using il2cpp::Method;

struct Api {
    il2cpp::Class* object = nullptr;
    Method* find_by_type = nullptr;
    Method* find_of_type = nullptr;
    Method* get_name = nullptr;
    Method* get_transform = nullptr;
    Method* get_game_object = nullptr;
    Method* get_position = nullptr;
    Method* set_position = nullptr;
    Method* get_forward = nullptr;
    Method* get_right = nullptr;
    Method* get_up = nullptr;
    Method* get_rotation = nullptr;
    Method* set_rotation = nullptr;
    Method* get_main_camera = nullptr;
    Method* get_fov = nullptr;
    Method* set_fov = nullptr;
    Method* world_to_screen = nullptr;
    Method* screen_width = nullptr;
    Method* screen_height = nullptr;
    Method* product_name = nullptr;
    Method* unity_version = nullptr;
    Method* unity_version_maj = nullptr;
    Method* get_target_fps = nullptr;
    Method* set_target_fps = nullptr;
    Method* get_vsync = nullptr;
    Method* set_vsync = nullptr;
    Method* get_time_scale = nullptr;
    Method* set_time_scale = nullptr;
    Method* get_unscaled_dt = nullptr;
    Method* get_delta_time = nullptr;
    Method* get_gravity = nullptr;
    Method* set_gravity = nullptr;
    Method* get_linear_velocity = nullptr;
    Method* set_linear_velocity = nullptr;
    Method* get_kinematic = nullptr;
    Method* set_kinematic = nullptr;
    Method* set_detect_collisions = nullptr;
    Method* get_use_gravity = nullptr;
    Method* set_use_gravity = nullptr;
    Method* get_collider_enabled = nullptr;
    Method* set_collider_enabled = nullptr;
    Method* get_fog = nullptr;
    Method* set_fog = nullptr;
    Method* get_ambient_sky = nullptr;
    Method* set_ambient_sky = nullptr;
    Method* get_ambient_equator = nullptr;
    Method* set_ambient_equator = nullptr;
    Method* get_ambient_ground = nullptr;
    Method* set_ambient_ground = nullptr;
};

Api api;

il2cpp::Class* engine_class(const char* name) {
    return il2cpp::search_class(name, "UnityEngine");
}

Method* method(il2cpp::Class* klass, std::uint64_t rva, int args) {
    Method* m = il2cpp::method_by_rva(klass, rva, args);
    return m && m->address() ? m : nullptr;
}

template <typename T>
T get(Method* m, void* self = nullptr) {
    return m ? il2cpp::unbox<T>(m->invoke(self)) : T{};
}

void* get_object(Method* m, void* self = nullptr) {
    return m ? m->invoke(self) : nullptr;
}

template <typename T>
void set(Method* m, void* self, T value) {
    if (m) {
        void* args[] = { &value };
        m->invoke(self, args);
    }
}

} // namespace

void init() {
    il2cpp::Class* object = engine_class("Object");
    il2cpp::Class* component = engine_class("Component");
    il2cpp::Class* transform = engine_class("Transform");
    il2cpp::Class* camera = engine_class("Camera");
    il2cpp::Class* screen = engine_class("Screen");
    il2cpp::Class* application = engine_class("Application");
    il2cpp::Class* quality = engine_class("QualitySettings");
    il2cpp::Class* time = engine_class("Time");
    il2cpp::Class* physics = engine_class("Physics");
    il2cpp::Class* render_settings = engine_class("RenderSettings");
    il2cpp::Class* rigidbody = engine_class("Rigidbody");
    il2cpp::Class* collider = engine_class("Collider");

    api.object = object;
    // Unity 6000: FindObjectsByType(Type, FindObjectsInactive, FindObjectsSortMode).
    // FindObjectsOfType(Type), Application.get_unityVersion, and Physics.set_gravity are stripped.
    api.find_by_type = method(object, game::offsets::unity::find_objects_by_type, 3);
    api.get_name = method(object, game::offsets::unity::object_get_name, 0);
    api.get_transform = method(component, game::offsets::unity::component_get_transform, 0);
    api.get_game_object = method(component, game::offsets::unity::component_get_game_object, 0);
    api.get_position = method(transform, game::offsets::unity::transform_get_position, 0);
    api.set_position = method(transform, game::offsets::unity::transform_set_position, 1);
    api.get_forward = method(transform, game::offsets::unity::transform_get_forward, 0);
    api.get_right = method(transform, game::offsets::unity::transform_get_right, 0);
    api.get_up = method(transform, game::offsets::unity::transform_get_up, 0);
    api.get_rotation = method(transform, game::offsets::unity::transform_get_rotation, 0);
    api.set_rotation = method(transform, game::offsets::unity::transform_set_rotation, 1);
    api.get_main_camera = method(camera, game::offsets::unity::camera_get_main, 0);
    api.get_fov = method(camera, game::offsets::unity::camera_get_field_of_view, 0);
    api.set_fov = method(camera, game::offsets::unity::camera_set_field_of_view, 1);
    api.world_to_screen = method(camera, game::offsets::unity::camera_world_to_screen_point, 1);
    api.screen_width = method(screen, game::offsets::unity::screen_get_width, 0);
    api.screen_height = method(screen, game::offsets::unity::screen_get_height, 0);
    api.product_name = method(application, game::offsets::unity::application_get_product_name, 0);
    api.unity_version_maj = method(application, game::offsets::unity::application_get_unity_version_maj, 0);
    api.get_target_fps = method(application, game::offsets::unity::application_get_target_frame_rate, 0);
    api.set_target_fps = method(application, game::offsets::unity::application_set_target_frame_rate, 1);
    api.get_vsync = method(quality, game::offsets::unity::quality_get_vsync, 0);
    api.set_vsync = method(quality, game::offsets::unity::quality_set_vsync, 1);
    api.get_time_scale = method(time, game::offsets::unity::time_get_time_scale, 0);
    api.set_time_scale = method(time, game::offsets::unity::time_set_time_scale, 1);
    api.get_unscaled_dt = method(time, game::offsets::unity::time_get_unscaled_delta_time, 0);
    api.get_delta_time = method(time, game::offsets::unity::time_get_delta_time, 0);
    api.get_gravity = method(physics, game::offsets::unity::physics_get_gravity, 0);
    api.get_linear_velocity = method(rigidbody, game::offsets::unity::rigidbody_get_linear_velocity, 0);
    api.set_linear_velocity = method(rigidbody, game::offsets::unity::rigidbody_set_linear_velocity, 1);
    api.get_kinematic = method(rigidbody, game::offsets::unity::rigidbody_get_is_kinematic, 0);
    api.set_kinematic = method(rigidbody, game::offsets::unity::rigidbody_set_is_kinematic, 1);
    api.set_detect_collisions = method(rigidbody, game::offsets::unity::rigidbody_set_detect_collisions, 1);
    api.get_use_gravity = method(rigidbody, game::offsets::unity::rigidbody_get_use_gravity, 0);
    api.set_use_gravity = method(rigidbody, game::offsets::unity::rigidbody_set_use_gravity, 1);
    api.get_collider_enabled = method(collider, game::offsets::unity::collider_get_enabled, 0);
    api.set_collider_enabled = method(collider, game::offsets::unity::collider_set_enabled, 1);
    api.get_fog = method(render_settings, game::offsets::unity::render_get_fog, 0);
    api.set_fog = method(render_settings, game::offsets::unity::render_set_fog, 1);
    api.get_ambient_sky = method(render_settings, game::offsets::unity::render_get_ambient_sky, 0);
    api.set_ambient_sky = method(render_settings, game::offsets::unity::render_set_ambient_sky, 1);
    api.get_ambient_equator = method(render_settings, game::offsets::unity::render_get_ambient_equator, 0);
    api.set_ambient_equator = method(render_settings, game::offsets::unity::render_set_ambient_equator, 1);
    api.get_ambient_ground = method(render_settings, game::offsets::unity::render_get_ambient_ground, 0);
    api.set_ambient_ground = method(render_settings, game::offsets::unity::render_set_ambient_ground, 1);

    Method** slots[] = {
        &api.find_by_type, &api.get_name, &api.get_transform, &api.get_game_object,
        &api.get_position, &api.set_position, &api.get_forward, &api.get_right, &api.get_up,
        &api.get_rotation, &api.set_rotation, &api.get_main_camera, &api.get_fov, &api.set_fov,
        &api.world_to_screen, &api.screen_width, &api.screen_height, &api.product_name,
        &api.unity_version_maj, &api.get_target_fps, &api.set_target_fps, &api.get_vsync, &api.set_vsync,
        &api.get_time_scale, &api.set_time_scale, &api.get_unscaled_dt, &api.get_delta_time,
        &api.get_gravity, &api.get_linear_velocity, &api.set_linear_velocity, &api.get_kinematic,
        &api.set_kinematic, &api.set_detect_collisions, &api.get_use_gravity, &api.set_use_gravity,
        &api.get_collider_enabled, &api.set_collider_enabled, &api.get_fog, &api.set_fog,
        &api.get_ambient_sky, &api.set_ambient_sky, &api.get_ambient_equator, &api.set_ambient_equator,
        &api.get_ambient_ground, &api.set_ambient_ground,
    };
    const char* names[] = {
        "Object.FindObjectsByType", "Object.get_name", "Component.get_transform", "Component.get_gameObject",
        "Transform.get_position", "Transform.set_position", "Transform.get_forward", "Transform.get_right",
        "Transform.get_up", "Transform.get_rotation", "Transform.set_rotation", "Camera.get_main",
        "Camera.get_fieldOfView", "Camera.set_fieldOfView", "Camera.WorldToScreenPoint",
        "Screen.get_width", "Screen.get_height", "Application.get_productName",
        "Application.get_unityVersionMaj", "Application.get_targetFrameRate", "Application.set_targetFrameRate",
        "QualitySettings.get_vSyncCount", "QualitySettings.set_vSyncCount",
        "Time.get_timeScale", "Time.set_timeScale", "Time.get_unscaledDeltaTime", "Time.get_deltaTime",
        "Physics.get_gravity", "Rigidbody.get_linearVelocity", "Rigidbody.set_linearVelocity",
        "Rigidbody.get_isKinematic", "Rigidbody.set_isKinematic", "Rigidbody.set_detectCollisions",
        "Rigidbody.get_useGravity", "Rigidbody.set_useGravity", "Collider.get_enabled", "Collider.set_enabled",
        "RenderSettings.get_fog", "RenderSettings.set_fog",
        "RenderSettings.get_ambientSkyColor", "RenderSettings.set_ambientSkyColor",
        "RenderSettings.get_ambientEquatorColor", "RenderSettings.set_ambientEquatorColor",
        "RenderSettings.get_ambientGroundColor", "RenderSettings.set_ambientGroundColor",
    };
    const std::size_t count = sizeof(slots) / sizeof(slots[0]);
    std::size_t found = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (*slots[i]) {
            ++found;
        } else {
            LOG_WARN("Unity", "missing %s", names[i]);
        }
    }
    LOG_INFO("Unity", "resolved %zu/%zu engine methods from dump RVAs", found, count);
}

std::vector<void*> find_objects(il2cpp::Class* klass) {
    void* type = il2cpp::type_object(klass);
    if (!type) {
        return {};
    }
    void* array = nullptr;
    if (api.find_by_type) {
        int inactive = 0; // FindObjectsInactive.Exclude
        int sort_none = 0; // FindObjectsSortMode.None
        if (api.find_by_type->param_count() == 3) {
            void* args[] = { type, &inactive, &sort_none };
            array = api.find_by_type->invoke(nullptr, args);
        } else {
            void* args[] = { type, &sort_none };
            array = api.find_by_type->invoke(nullptr, args);
        }
    } else if (api.find_of_type) {
        void* args[] = { type };
        array = api.find_of_type->invoke(nullptr, args);
    }
    std::vector<void*> found = il2cpp::array_to_vector<void*>(array);
    std::vector<void*> objects;
    objects.reserve(found.size());
    for (void* object : found) {
        if (il2cpp::is_readable_instance(object, klass)) {
            objects.push_back(object);
        }
    }
    return objects;
}

std::string name(void* object) {
    return object ? il2cpp::string_from_il2cpp(get_object(api.get_name, object)) : std::string{};
}

void* transform(void* component) {
    return component ? get_object(api.get_transform, component) : nullptr;
}

void* game_object(void* component) {
    return component ? get_object(api.get_game_object, component) : nullptr;
}

Vector3 position(void* transform) {
    return transform ? get<Vector3>(api.get_position, transform) : Vector3{};
}

void set_position(void* transform, Vector3 position) {
    if (transform) {
        set(api.set_position, transform, position);
    }
}

Vector3 forward(void* transform) {
    return transform ? get<Vector3>(api.get_forward, transform) : Vector3{};
}

Vector3 right(void* transform) {
    return transform ? get<Vector3>(api.get_right, transform) : Vector3{};
}

Vector3 up(void* transform) {
    return transform ? get<Vector3>(api.get_up, transform) : Vector3{};
}

Quaternion rotation(void* transform) {
    return transform ? get<Quaternion>(api.get_rotation, transform) : Quaternion{};
}

void set_rotation(void* transform, Quaternion rotation) {
    if (transform) {
        set(api.set_rotation, transform, rotation);
    }
}

void* main_camera() {
    return get_object(api.get_main_camera);
}

float field_of_view(void* camera) {
    return camera ? get<float>(api.get_fov, camera) : 0.0f;
}

void set_field_of_view(void* camera, float fov) {
    if (camera) {
        set(api.set_fov, camera, fov);
    }
}

bool world_to_screen(void* camera, Vector3 world, Vector3& screen) {
    if (!camera || !api.world_to_screen) {
        return false;
    }
    void* args[] = { &world };
    void* boxed = api.world_to_screen->invoke(camera, args);
    if (!boxed) {
        return false;
    }
    screen = il2cpp::unbox<Vector3>(boxed);
    return screen.z > 0.0f;
}

int screen_width() { return get<int>(api.screen_width); }
int screen_height() { return get<int>(api.screen_height); }
std::string product_name() { return il2cpp::string_from_il2cpp(get_object(api.product_name)); }
std::string unity_version() {
    if (api.unity_version) {
        return il2cpp::string_from_il2cpp(get_object(api.unity_version));
    }
    if (api.unity_version_maj) {
        return std::to_string(get<int>(api.unity_version_maj));
    }
    return {};
}
int target_frame_rate() { return get<int>(api.get_target_fps); }
void set_target_frame_rate(int fps) { set(api.set_target_fps, nullptr, fps); }
int vsync_count() { return get<int>(api.get_vsync); }
void set_vsync_count(int count) { set(api.set_vsync, nullptr, count); }
float time_scale() { return api.get_time_scale ? get<float>(api.get_time_scale) : 1.0f; }
void set_time_scale(float scale) { set(api.set_time_scale, nullptr, scale); }
float unscaled_delta_time() { return api.get_unscaled_dt ? get<float>(api.get_unscaled_dt) : 0.0f; }
float delta_time() { return api.get_delta_time ? get<float>(api.get_delta_time) : 0.0f; }
Vector3 gravity() { return get<Vector3>(api.get_gravity); }
void set_gravity(Vector3 gravity) { set(api.set_gravity, nullptr, gravity); }

Vector3 linear_velocity(void* rigidbody) {
    return rigidbody ? get<Vector3>(api.get_linear_velocity, rigidbody) : Vector3{};
}
void set_linear_velocity(void* rigidbody, Vector3 velocity) {
    if (rigidbody) {
        set(api.set_linear_velocity, rigidbody, velocity);
    }
}
bool is_kinematic(void* rigidbody) { return rigidbody && get<bool>(api.get_kinematic, rigidbody); }
void set_kinematic(void* rigidbody, bool kinematic) {
    if (rigidbody) {
        set(api.set_kinematic, rigidbody, kinematic);
    }
}
void set_detect_collisions(void* rigidbody, bool detect) {
    if (rigidbody) {
        set(api.set_detect_collisions, rigidbody, detect);
    }
}
bool use_gravity(void* rigidbody) { return rigidbody && get<bool>(api.get_use_gravity, rigidbody); }
void set_use_gravity(void* rigidbody, bool enabled) {
    if (rigidbody) {
        set(api.set_use_gravity, rigidbody, enabled);
    }
}
bool collider_enabled(void* collider) { return collider && get<bool>(api.get_collider_enabled, collider); }
void set_collider_enabled(void* collider, bool enabled) {
    if (collider) {
        set(api.set_collider_enabled, collider, enabled);
    }
}

bool fog() { return get<bool>(api.get_fog); }
void set_fog(bool enabled) { set(api.set_fog, nullptr, enabled); }
Color ambient_sky() { return get<Color>(api.get_ambient_sky); }
void set_ambient_sky(Color color) { set(api.set_ambient_sky, nullptr, color); }
Color ambient_equator() { return get<Color>(api.get_ambient_equator); }
void set_ambient_equator(Color color) { set(api.set_ambient_equator, nullptr, color); }
Color ambient_ground() { return get<Color>(api.get_ambient_ground); }
void set_ambient_ground(Color color) { set(api.set_ambient_ground, nullptr, color); }

} // namespace il2cpp_base::unity

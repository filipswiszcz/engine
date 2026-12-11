#ifndef ARM_ENGINE_H
#define ARM_ENGINE_H

#ifdef __APPLE__
    #define GL_SILENCE_DEPRECATION
    #define GLFW_INCLUDE_GLCOREARB
    #include <GLFW/glfw3.h>
#else
    #include <GL/glew.h>
    #include <GLFW/glfw3.h>
#endif

#include "assets.h"
#include "common.h"
#include "math.h" // temp
#include "memory.h"
#include "physics.h" // temp
#include "renderer.h"
#include "simulation.h"

#define ENGINE_WINDOW_WIDTH 1920 // px
#define ENGINE_WINDOW_HEIGHT 1080
#define ENGINE_WINDOW_NAME "ARM ENGINE (Build v0.0.3)"

#define ENGINE_CLOCK_SIMULATION_FIXED_TIMESTEP (1.0 / 60.0) // 60 fps
#define ENGINE_CLOCK_ANIMATION_FIXED_TIMESTEP (1.0 / 8.0) // 8 fps

#define ENGINE_GRID_CELL_WIDTH 10 // px

namespace core {

typedef struct {
    GLFWwindow *window;
    u32 width, height;
    std::string name; // dont use string u mf
    i32 keys[512]; // weirdo
    i32 kstates[512]; // key states
} platform_t;

typedef struct {
    struct {f64 accum;} phys;
    struct {f64 accum;} anim;
    
    struct {
        f64 timer;
        u32 counter;
    } framerate;

    f64 lft, dt; // last frame time, delta time
} clock_t;

typedef struct {
    v3 pos, tpos, hpos;
    f32 yaw, pitch;
    f64 mx, my;
    f32 speed, sens;
    u8 lock;
} camera_t;

enum class gizmo_type : u8 {
    TRANSLATE,
    ROTATE,
    SCALE
};

typedef struct { // temp jhere
    gizmo_type type;
    v3 pos;
    f64 mx, my;
    aabb_collider_t colliders[3];
    v4 colors[3]; // ultra temp
    f32 step;
    u8 axis;
    u8 visible;
    u8 lock;
} gizmo_t;

typedef struct { // temp
    u16 id;
    v3 pos, origin;
    aabb_collider_t collider;
    v4 color;
    //..
} object_t;

enum class viewport_mode : u8 {
    SELECTION,
    ROAM
};

enum class engine_status : u8 {
    SUCCESS = 0,
    GLFW_FAILED,
    GLEW_FAILED,
    OUT_OF_MEMORY,
    ASSET_REGISTRY_ERROR
};

class engine {
public:
    [[nodiscard]] engine_status initialize(void);
    void tick(void);
    void terminate(void);
private:
    static constexpr u32 SYS_MEMORY_CAPACITY = 64U * MiB;
    static constexpr u32 ASSET_REGISTRY_MEMORY_CAPACITY = 8U * MiB;
    static constexpr u32 RENDERER_MEMORY_CAPACITY = 16 * MiB;

    platform_t platform;
    clock_t clock;

    // sys_allocator allocator;
    linear_allocator allocator;
    
    asset_registry asset_registry;
    
    renderer::renderer renderer;

    Mat4_t projection; // ultra temp
    Mat4_t view; // ultra temp
    aabb_collider_t collider; // ultra temp

    camera_t camera;
    gizmo_t gizmo;

    object_t objects[4];
    i32 selected_obj;

    viewport_mode mode;

    u8 is_fullscreen = 0;
    
    // Simulation simulation;
    // grid polygons init

    static void framebuffer_size_callback(GLFWwindow* window, i32 width, i32 height);
    static void key_callback(GLFWwindow *window, i32 key, i32 scancode, i32 action, i32 mods);
    // static void mouse_callback(GLFWwindow *window, i32 button, i32 action, i32 mods);

    void register_key(i32 key, i32 action);
    void handle_keyboard(void);
    void handle_mouse(void);

    void update_gizmo(void);
};

} // namespace core

#endif // !ARM_ENGINE_H
#ifndef ARM_RENDERER_H
#define ARM_RENDERER_H

#include <filesystem>

#include "common.h"
#include "math.h"
#include "memory.h"
#include "shader.h"

#define RENDERER_GRAPHICS_API "OpenGL" // "DX12", "Vulkan"

#define DEBUG_RENDERER_MESH_SHADER_ID 0
#define DEBUG_RENDERER_GRID_SHADER_ID 1
#define DEBUG_RENDERER_LINE_SHADER_ID 2
#define DEBUG_RENDERER_DOT_SHADER_ID 3

namespace renderer {

typedef u16 shID; // shader
typedef u16 txID; // texture
typedef u16 maID; // material
typedef u16 meID; // mesh
typedef u16 moID; // model
typedef u16 skID; // skeleton

enum class texture_status : u8 {
    SUCCESS = 0,
    FILE_NOT_FOUND,
    COMPILATION_FAILED,
    LINK_FAILED,
    CREATION_FAILED
};

class texture {
public:
    texture() : id(0), width(0), height(0), format(0), channels(0) {}
    texture_status initialize(std::string path);
private:
    u32 id;
    i32 width, height;
    i32 format, channels;
    std::string read(const char *path);
    texture_status bind(void);
    texture_status destroy(void);
};

// enum class MaterialType : u8 {};

struct material {
    shID shader; // temp
    v4 base_color;

    f32 metallic;
    f32 roughness;

    txID albedo;
    txID normal;
    txID met_roughness;
    txID occlusion;
    txID emissive;
};

struct mesh {
    u32 vao, vbo, ibo;
    u32 vert_counter;
    u32 ind_counter; // mv to size?
    u8 skinned;
};

struct bone {
    i32 parent;
    m4 inverse_bind;
    m4 local_transform;
};

struct skeleton {
    bone *bones;
    u32 counter;
};

struct skeleton_pose {
    m4 *transforms;
    u32 counter;
};

struct model_part {
    meID mesh;
    maID material;
};

struct model {
    model_part *parts;
    u32 part_counter;
    skID skeleton;
};

struct transform {
    v3 position;
    q4 rotation;
    v3 scale;
};

typedef struct {
    m4 view_proj;
    v3 pos; // with padding (std140)
    f32 padd; // can i just use v4?
} GPU_camera_data_t;

typedef struct {
    m4 transform;
    v4 tint;
} GPU_instance_data_t;

typedef struct {
    v3 start, end;
    v4 color;
    f32 thickness;
} GPU_line_data_t;

typedef struct {
    v3 pos;
    v4 color;
    f32 thickness;
} GPU_dot_data_t;

enum class renderer_status : u8 {
    SUCCESS = 0,
    FILE_NOT_FOUND,
    FILE_READ_ERROR,
    FILE_WRITE_ERROR,
    OUT_OF_MEMORY,
    CAPACITY_EXCEEDED
};

enum class renderer_pass : u8 {
    SHADOW = 0,
    DEPTH_PREPASS,
    OPAQUE,
    SKYBOX,
    ALPHA_TEST,
    TRANSPARENT,
    PARTICLES,
    POST_PROCESS,
    UI,
    DEBUG
};

enum class renderer_command_type : u8 {
    GRID = 0,
    MESH,
    TEXT,
    LINE,
    DOT
};

typedef struct {
    u64 key; // sort key

    renderer_command_type type;

    meID mesh;
    maID material;

    u32 instance;
} renderer_command_t;

class renderer {
public:
    [[nodiscard]] renderer_status initialize(void * const memory_block, const size_t block_size);
    void read_shaders(const char *path);
    void read_textures(const char *path);
    void read_materials(const char *path);
    void read_meshes(const char *path);
    void read_models(const char *path);
    void push_cmd(v4 color); // ? (grid)
    void push_cmd(meID mesh, maID material, m4 transform, v4 tint); // mesh
    // void push_cmd(const char *mesh, ..) look up table [str => meID?]?
    void push_cmd(moID model, m4 transform, v4 tint); // model
    void push_cmd(const char *text, v2 pos, f32 scale, v4 color); // text
    void push_cmd(v3 start, v3 end, v4 color, f32 thickness); // line
    void push_cmd(v3 pos, v4 color, f32 thickness); // dot
    // void draw(void);
    void draw(m4 view_proj, v3 cam_pos); // temp solution
    void terminate(void);
// protected:
    void init_preview_cube(void);
    void init_preview_cone(void);
private:
    static constexpr u32 MAX_SHADERS = 16;
    static constexpr u32 MAX_TEXTURES = 64;
    static constexpr u32 MAX_MATERIALS = 128;
    static constexpr u32 MAX_MESHES = 128;
    static constexpr u32 MAX_MODELS = 64;
    static constexpr u32 MAX_SKELETONS = 64;
    static constexpr u32 MAX_INSTANCES = 2048;
    static constexpr u32 MAX_LINES = 4096;
    static constexpr u32 MAX_DOTS = 2048;
    static constexpr u32 CHUNK_SIZE = 512;

    core::linear_allocator allocator;

    shader shaders[MAX_SHADERS];
    texture textures[MAX_TEXTURES];

    struct material materials[MAX_MATERIALS];
    struct mesh meshes[MAX_MESHES];
    struct model models[MAX_MODELS];
    struct skeleton skeletons[MAX_SKELETONS];

    renderer_command_t commands[MAX_INSTANCES];
    u32 cmd_counter = 0;
    GPU_instance_data_t instances[MAX_INSTANCES];
    u32 inst_counter = 0;
    GPU_line_data_t lines[MAX_LINES];
    u32 line_counter = 0;
    GPU_dot_data_t dots[MAX_DOTS];
    u32 dot_counter = 0;

    struct {
        struct {u32 ubo;} camera;
        struct {u32 vao;} grid;
        struct {u32 ubo;} mesh;
        struct {u32 vao, vbo;} text;
        struct {u32 vao, vbo;} line;
        struct {u32 vao, vbo;} dot;
    } gpu;
};

} // renderer

#endif // !ARM_RENDERER_H
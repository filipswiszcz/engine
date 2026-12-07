#ifndef ARM_ASSETS_H
#define ARM_ASSETS_H

// #define CGLTF_IMPLEMENTATION
// #include <cgltf/cgltf.h>

#include "memory.h"

namespace core {

typedef u16 asID;

constexpr asID INVALID_ASSET = 0; 

enum class asset_type : u8 {
    UNKNOWN = 0,
    AUDIO,
    TEXTURE,
    MODEL
};

struct asset_extension {
    const char *name;
    asset_type type;
};

static constexpr asset_extension ASSET_EXTENSIONS[11] = {
    {"aiff", asset_type::AUDIO},
    {"mp3", asset_type::AUDIO},
    {"wav", asset_type::AUDIO},
    {"ogg", asset_type::AUDIO},
    {"jpg", asset_type::TEXTURE},
    {"jpeg", asset_type::TEXTURE},
    {"png", asset_type::TEXTURE},
    {"fbx", asset_type::MODEL},
    {"gltf", asset_type::MODEL},
    {"glb", asset_type::MODEL},
    {"obj", asset_type::MODEL}
};

enum class asset_state : u8 {
    UNINITIALIZED = 0,
    INDEXED,
    LOADING,
    LOADED,
    UNLOADING,
    FAILED
};

enum class asset_registry_status : u8 {
    SUCCESS = 0,
    FILE_NOT_FOUND,
    FILE_READ_ERROR,
    FILE_WRITE_ERROR,
    OUT_OF_MEMORY,
    CAPACITY_EXCEEDED,
    INVALID_ARGUMENT
};

struct asset_descriptor { // move to SoA
    asID id;
    asset_type type;
    asset_state state;
    u32 ref_counter;
    char filepath[256]; // it will fill my cpu cache lines
    // void *data;
};

class asset_registry {
public:
    [[nodiscard]] asset_registry_status initialize(void * const memory_block, const size_t block_size) noexcept;
    [[nodiscard]] asset_registry_status index_assets(const char *dirpath) noexcept;
    
    [[nodiscard]] asID find_asset(const char *filepath) const noexcept;
    [[nodiscard]] asID load_asset(const char *filepath) noexcept;
    [[nodiscard]] asset_registry_status release_asset(const asID id) noexcept;
private:
    static constexpr u32 MAX_ASSETS = 256;
    static constexpr u32 MAX_TEXTURES = 16;
    static constexpr u32 MAX_MATERIALS = 32;
    static constexpr u32 MAX_MESHES = 64;
    static constexpr u32 MAX_MODELS = 32;

    // static asserts?
        // check if all maxes are < max assets?
    // static_assert((MAX_TEXTURES + MAX_MODELS) <= MAX_ASSETS, "");

    static constexpr size_t ASSET_DESCRIPTORS_CAPACITY = MAX_ASSETS * sizeof(asset_descriptor);
    // static constexpr size_t TEXTURES_CAPACITY = MAX_TEXTURES * sizeof(texture);
    // static constexpr size_t MODELS_CAPACITY = MAX_MODELS * sizeof(model);
    
    linear_allocator allocator;

    asset_descriptor *asset_descriptors;
    u32 asset_counter = 0;

    // textures;
    // models;
    //..

    asset_type _get_file_type(const char *extension) noexcept;

    [[nodiscard]] asset_registry_status _read_gltf_file(const asset_descriptor *descriptor) noexcept;
};

}

#endif // !ARM_ASSETS_H
#include <filesystem>

#include "assets.h"

namespace core {

asset_registry_status asset_registry::initialize(void * const memory_block, const size_t block_size) noexcept {
    if (this->allocator.initialize(memory_block, block_size) != allocator_status::SUCCESS) {
        return asset_registry_status::OUT_OF_MEMORY;
    }

    allocation_result asset_desc_alloc_result = this->allocator.allocate(ASSET_DESCRIPTORS_CAPACITY, alignof(asset_descriptor));
    if (asset_desc_alloc_result.status != allocator_status::SUCCESS) {
        return asset_registry_status::OUT_OF_MEMORY;
    }

    this->asset_descriptors = static_cast<asset_descriptor*>(asset_desc_alloc_result.block);

    //..

    return asset_registry_status::SUCCESS;
}

asset_registry_status asset_registry::index_assets(const char *dirpath) noexcept {
    if (dirpath == nullptr) {
        return asset_registry_status::INVALID_ARGUMENT;
    }

    std::error_code error_code;
    if (!std::filesystem::exists(dirpath, error_code)) {
        return asset_registry_status::FILE_NOT_FOUND;
    }

    for (const auto &entry : std::filesystem::recursive_directory_iterator(dirpath, error_code)) {
        if (!entry.is_regular_file(error_code)) {
            continue;
        }

        const char *filepath = entry.path().generic_string().c_str();

        // check file type etc

        //..
    }

    return asset_registry_status::SUCCESS;
}

// asset_registry_status asset_registry::_read_gltf_file(const char *filepath) noexcept {
//     return asset_registry_status::SUCCESS;
// }

}
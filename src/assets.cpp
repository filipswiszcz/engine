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

        std::filesystem::path filepath = entry.path();

        asset_type type = this->_get_file_type(filepath.extension().string().c_str());

        asset_descriptor descriptor = {0};
        this->asset_descriptors[this->asset_counter].id = this->asset_counter; // do i even need id?
        this->asset_descriptors[this->asset_counter].type = type;
        this->asset_descriptors[this->asset_counter].state = asset_state::INDEXED;
        this->asset_descriptors[this->asset_counter].ref_counter = 0;
        std::strcpy(this->asset_descriptors[this->asset_counter].filepath, filepath.string().c_str());

        this->asset_counter++;

        // check file type etc
        // switch (auto filepath = entry.path(); filepath.extension()) {
        //     case ""
        // }

        //..
    }

    // std::cout << "assets: " << this->asset_counter << std::endl;
    // std::cout << "asset_0_type: " << static_cast<i32>(this->asset_descriptors[0].type) << std::endl;

    return asset_registry_status::SUCCESS;
}

/* PRIVATE */

// asset_registry_status asset_registry::_read_gltf_file(const char *filepath) noexcept {
//     return asset_registry_status::SUCCESS;
// }

asset_type asset_registry::_get_file_type(const char *extension) noexcept {
    if (extension == nullptr || *extension == '\0') {
        return asset_type::UNKNOWN;
    }
    if (*extension == '.') {
        ++extension;
    }

    for (auto &entry : ASSET_EXTENSIONS) { // lower case the extension
        if (std::strcmp(entry.name, extension) == 0) {
            return entry.type;
        }
    }

    return asset_type::UNKNOWN;
}

}
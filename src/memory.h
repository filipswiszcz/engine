#ifndef ARM_MEMORY_H
#define ARM_MEMORY_H

#include "common.h"

static constexpr size_t default_alignment = alignof(std::max_align_t);

namespace core {

enum class allocator_status : u8 {
    SUCCESS = 0,
    OUT_OF_MEMORY,
    INVALID_ARGUMENT,
    INVALID_CAPACITY,
    INVALID_SIZE,
    INVALID_ALIGNMENT,
    UNMAP_FAIL
};

struct allocation_result {
    allocator_status status;
    void *block;
};

class sys_allocator { // stateless
public:
    [[nodiscard]] allocation_result allocate(const size_t size);
    [[nodiscard]] allocator_status free(void * const block, const size_t size);
};

class linear_allocator {
public:
    [[nodiscard]] allocator_status initialize(void * const head, const size_t capacity);
    [[nodiscard]] allocation_result allocate(const size_t size, const size_t alignment = default_alignment);
    void reset(void);

    u8 *get_head(void) const {return head;}
private:
    u8 *head;
    size_t used;
    size_t capacity;
};

class pool_allocator {
public:
    [[nodiscard]] allocator_status initialize(void * const head, const size_t capacity, const size_t chunk_size, const size_t alignment = default_alignment);
    [[nodiscard]] allocation_result allocate(void);
    [[nodiscard]] allocator_status free(void * const block);
    void reset(void);
private:
    struct node {
        node *next;
    };

    u8 *head;
    size_t used;
    size_t chunk_size;
    u32 chunk_counter;

    node *nodes;
};

class double_buffered_allocator {
public:
    [[nodiscard]] allocator_status initialize(void * const head, const size_t capacity) noexcept;
    [[nodiscard]] allocation_result allocate(const size_t size, const size_t alignment = default_alignment) noexcept;
    void swap(void) noexcept;
    void reset(void) noexcept;
private:
    linear_allocator allocators[2];
    u8 active_allocator;
};

}

#endif // !ARM_MEMORY_H
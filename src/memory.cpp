#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#elif defined(__linux__) || defined(__APPLE__) || defined(__unix__)
    #include <sys/mman.h>
#endif

#include "memory.h"

namespace core {

// SYSTEM ALLOCATOR

allocation_result sys_allocator::allocate(const size_t size) {
    if (!ENGINE_ASSERT(size > 0)) {
        return {allocator_status::INVALID_SIZE, nullptr};
    }

    void *block = nullptr;

#if defined(_WIN32)
    block = VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#elif defined(__linux__) || defined(__APPLE__) || defined(__unix__)
    block = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); // raw block of zeroed RAM (unbacked by a file)
    if (block == MAP_FAILED) {
        block = nullptr;
        ENGINE_LOG("SYS_ALLOC_ERR: Failed to create a new mapping!");
    }
#else
    ENGINE_LOG("SYS_ALLOC_ERR: Platform not supported!");
#endif

    if (!ENGINE_ASSERT(block != nullptr)) {
        return {allocator_status::OUT_OF_MEMORY, nullptr};
    }

    return {allocator_status::SUCCESS, block};
}

allocator_status sys_allocator::free(void * const block, size_t size) {
    if (!ENGINE_ASSERT(block != nullptr)) {
        return allocator_status::INVALID_ARGUMENT;
    }

#if defined(_WIN32)
    if (VirtualFree(block, 0, MEM_RELEASE) == 0) {
        return allocator_status::UNMAP_FAIL;
    }
#elif defined(__linux__) || defined(__APPLE__) || defined(__unix__)
    if (munmap(block, size) != 0) {
        return allocator_status::UNMAP_FAIL;
    }
#endif

    return allocator_status::SUCCESS;
}

// LINEAR ALLOCATOR

allocator_status linear_allocator::initialize(void * const head, const size_t capacity) {
    if (!ENGINE_ASSERT(head != nullptr)) return allocator_status::INVALID_ARGUMENT;
    if (!ENGINE_ASSERT(capacity > 0)) return allocator_status::INVALID_CAPACITY;

    this->head = static_cast<u8*>(head);
    this->used = 0;
    this->capacity = capacity;

    return allocator_status::SUCCESS;
}

allocation_result linear_allocator::allocate(const size_t size, const size_t alignment) {
    if (!ENGINE_ASSERT(size > 0)) return {allocator_status::INVALID_SIZE, nullptr};
    if (!ENGINE_ASSERT((alignment & (alignment - 1)) == 0)) return {allocator_status::INVALID_ALIGNMENT, nullptr};

    const uintptr_t caddr = reinterpret_cast<uintptr_t>(this->head + this->used);
    const uintptr_t naddr = ((caddr + (alignment - 1)) & ~(alignment - 1));

    const size_t padding = naddr - caddr;

    if (this->used + padding + size > this->capacity) {
        return {allocator_status::OUT_OF_MEMORY, nullptr};
    }

    // size_t available = this->capacity - this->used;
    // if (available < padding || (available -= padding) < size) {
    //     return {allocator_status::OUT_OF_MEMORY, nullptr};
    // }

    this->used += (padding + size);

    return {allocator_status::SUCCESS, reinterpret_cast<void*>(naddr)};
}

void linear_allocator::reset(void) {
    this->used = 0;
}

// POOL ALLOCATOR

allocator_status pool_allocator::initialize(void * const head, const size_t capacity, const size_t chunk_size, const size_t alignment) {
    if (!ENGINE_ASSERT(head != nullptr)) return allocator_status::INVALID_ARGUMENT;
    if (!ENGINE_ASSERT(capacity > 0)) return allocator_status::INVALID_CAPACITY;
    if (!ENGINE_ASSERT(chunk_size > 0)) return allocator_status::INVALID_SIZE;
    if (!ENGINE_ASSERT(alignment > 0 && ((alignment & (alignment - 1)) == 0))) return allocator_status::INVALID_ALIGNMENT;

    const size_t effective_alignment = (alignment > alignof(node)) ? alignment : alignof(node);
    size_t aligned_chunk_size = ((chunk_size > sizeof(node)) ? chunk_size : sizeof(node));
    aligned_chunk_size = ((aligned_chunk_size + (effective_alignment - 1)) & ~(effective_alignment - 1));

    const uintptr_t caddr = reinterpret_cast<uintptr_t>(head);
    const uintptr_t naddr = ((caddr + (effective_alignment - 1)) & ~(effective_alignment - 1));

    const size_t padding = naddr - caddr;
    if (padding >= capacity) {
        return allocator_status::INVALID_CAPACITY;
    }

    const size_t chunk_counter = (capacity - padding) / aligned_chunk_size;
    if (chunk_counter == 0) {
        return allocator_status::INVALID_CAPACITY;
    }

    this->head = reinterpret_cast<u8*>(naddr);
    this->chunk_size = aligned_chunk_size;
    this->chunk_counter = chunk_counter;

    this->reset();

    return allocator_status::SUCCESS;
}

allocation_result pool_allocator::allocate(void) {
    if (this->nodes == nullptr) {
        return {allocator_status::OUT_OF_MEMORY, nullptr};
    }

    struct node *node = this->nodes;
    this->nodes = node->next;
    this->used += 1;

    return {allocator_status::SUCCESS, reinterpret_cast<void*>(node)};
}

allocator_status pool_allocator::free(void * const ptr) {
    if (!ENGINE_ASSERT(ptr != nullptr)) {
        return allocator_status::INVALID_ARGUMENT;
    }
    if (!ENGINE_ASSERT(this->used > 0)) {
        return allocator_status::INVALID_ARGUMENT;
    }

    const uintptr_t ptr_addr = reinterpret_cast<uintptr_t>(ptr);
    const uintptr_t start_addr = reinterpret_cast<uintptr_t>(this->head);
    const uintptr_t end_addr = start_addr + (this->chunk_counter * this->chunk_size);

    if (!ENGINE_ASSERT(ptr_addr >= start_addr && ptr_addr < end_addr)) {
        return allocator_status::INVALID_ARGUMENT;
    }
    if (!ENGINE_ASSERT(((ptr_addr - start_addr) % this->chunk_size) == 0)) {
        return allocator_status::INVALID_ALIGNMENT;
    }

    struct node *node = reinterpret_cast<struct node*>(ptr);
    node->next = this->nodes;
    this->nodes = node;
    this->used -= 1;

    return allocator_status::SUCCESS;
}

void pool_allocator::reset(void) {
    this->used = 0;

    if (this->chunk_counter == 0) {
        this->nodes = nullptr;
        return;
    }

    this->nodes = reinterpret_cast<struct node*>(this->head);

    struct node *node = this->nodes;
    for (u32 i = 0; i < this->chunk_counter - 1; i++) {
        const uintptr_t next_addr = reinterpret_cast<uintptr_t>(node) + this->chunk_size;
        node->next = reinterpret_cast<struct node*>(next_addr);
        node = node->next;
    }

    node->next = nullptr; 
}

// DOUBLE BUFFERED ALLOCATOR

allocator_status double_buffered_allocator::initialize(void * const head, const size_t capacity) noexcept {
    if (!ENGINE_ASSERT(head != nullptr)) {
        return allocator_status::INVALID_ARGUMENT;
    }
    if (!ENGINE_ASSERT(capacity >= 2)) {
        return allocator_status::INVALID_CAPACITY;
    }

    const size_t half_capacity = (capacity * 0.5);
    u8 * const base = static_cast<u8*>(head);

    allocator_status status = this->allocators[0].initialize(base, half_capacity);
    if (status != allocator_status::SUCCESS) {
        return status;
    }
    status = this->allocators[1].initialize((base + half_capacity), half_capacity);
    if (status != allocator_status::SUCCESS) {
        return status;
    }

    this->active_allocator = 0U;

    return allocator_status::SUCCESS;
}

allocation_result double_buffered_allocator::allocate(const size_t size, const size_t alignment) noexcept {
    return this->allocators[this->active_allocator].allocate(size, alignment);
}

void double_buffered_allocator::swap(void) noexcept {
    this->active_allocator = static_cast<u8>(this->active_allocator ^ 1U);
    this->allocators[this->active_allocator].reset();
}

void double_buffered_allocator::reset(void) noexcept {
    this->allocators[0].reset();
    this->allocators[1].reset();
    this->active_allocator = 0U;
}


}
#include "arena.h"

#if HAVE_LINUX
#include <sys/mman.h>
#include <unistd.h>
#include <dlfcn.h>
#include <sys/sysinfo.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#elif HAVE_WINDOWS
#define WIN32_LEAN_AND_MEAN
#undef min
#undef max
#include <windows.h>
#else
#error "OS not supported"
#endif

#include <stdio.h>
#include <stdlib.h>

//////////////////////////////
// Convenience macros

#define align_pow2(x, b) (((x) + (b) - 1) & (~((b) - 1)))
#define clamp_top(a, max) min(a, max)
#define clamp_bottom(a, min) max(a, min)

#if HAVE_ASAN
C_LINKAGE void __asan_poison_memory_region(const volatile void *addr,
                                           size_t size);
C_LINKAGE void __asan_unpoison_memory_region(const volatile void *addr,
                                             size_t size);
#define asan_poison_memory_region(addr, size) \
        __asan_poison_memory_region((addr), (size))
#define asan_unpoison_memory_region(addr, size) \
        __asan_unpoison_memory_region((addr), (size))
#else
#define asan_poison_memory_region(addr, size) ((void)(addr), (void)(size))
#define asan_unpoison_memory_region(addr, size) ((void)(addr), (void)(size))
#endif

//////////////////////////////
// OS

void os_get_system_info(struct os_system_info **outInfo)
{
        static struct os_system_info info = { 0 };
        static int is_cached = 0;
        if (!is_cached) {
#if HAVE_ANDROID
                info.logical_processor_count = sysconf(_SC_NPROCESSORS_ONLN);
                info.page_size = (uint64_t)getpagesize();
                info.large_page_size = mb(2);
                info.allocation_granularity = info.page_size;
#elif HAVE_LINUX
                info.logical_processor_count = (uint32_t)get_nprocs();
                info.page_size = (uint64_t)getpagesize();
                info.large_page_size = mb(2);
                info.allocation_granularity = info.page_size;
#elif HAVE_WINDOWS
                SYSTEM_INFO sys_info = { 0 };
                GetSystemInfo(&sys_info);
                info.logical_processor_count = sys_info.dwNumberOfProcessors;
                info.page_size = sys_info.dwPageSize;
                info.large_page_size = GetLargePageMinimum();
                info.allocation_granularity = sys_info.dwAllocationGranularity;
#else
#error "OS not supported"
#endif
                is_cached = 1;
        }

        *outInfo = &info;
}

void *os_memory_reserve(size_t size)
{
#if HAVE_LINUX
        void *result =
                mmap(0, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (result == MAP_FAILED) {
                result = 0;
        }
        return result;
#elif HAVE_WINDOWS
        return VirtualAlloc(0, size, MEM_RESERVE, PAGE_READWRITE);
#else
#error "Unsupported platform"
#endif
}

void os_memory_release(void *ptr, size_t size)
{
#if HAVE_LINUX
        munmap(ptr, size);
#elif HAVE_WINDOWS
        UNUSED(size);
        VirtualFree(ptr, 0, MEM_RELEASE);
#else
#error "Unsupported platform"
#endif
}

void os_memory_commit(void *ptr, size_t size)
{
#if HAVE_LINUX
        int res = mprotect(ptr, size, PROT_READ | PROT_WRITE);
        if (res < 0) {
                FAIL_MSG("mprotect failed to commit memory: %s",
                         strerror(errno));
        }
#elif HAVE_WINDOWS
        VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE);
#else
#error "Unsupported platform"
#endif
}

void os_memory_decommit(void *ptr, size_t size)
{
#if HAVE_LINUX
        madvise(ptr, size, MADV_DONTNEED);
        mprotect(ptr, size, PROT_NONE);
#elif HAVE_WINDOWS
        VirtualFree(ptr, size, MEM_DECOMMIT);
#else
#error "Unsupported platform"
#endif
}

//////////////////////////////
// Arena

static void arena_scratch_alloc(void);
static void arena_scratch_release(void);

void arena_init(void)
{
        arena_scratch_alloc();
}

void arena_shutdown(void)
{
        arena_scratch_release();
}

struct arena *arena_alloc_from_config(struct arena_config *config)
{
        uint64_t reserve_size = config->reserve_size + ARENA_HEADER_SIZE;
        uint64_t commit_size = config->commit_size;

        struct os_system_info *system_info;
        os_get_system_info(&system_info);

        reserve_size = align_pow2(reserve_size, system_info->page_size);
        commit_size = align_pow2(commit_size, system_info->page_size);

        void *base = os_memory_reserve(reserve_size);
        os_memory_commit(base, commit_size);

        if (!base) {
                FAIL_MSG("Failed to reserve memory for arena");
        }

        struct arena *arena = (struct arena *)base;
        arena->current = arena;
        arena->committed_size = config->commit_size;
        arena->reserved_size = config->reserve_size;
        arena->base_position = 0;
        arena->position = ARENA_HEADER_SIZE;
        arena->commit = commit_size;
        arena->reserved = reserve_size;
        arena->free_size = 0;
        arena->free_last = NULL;

        asan_poison_memory_region(base, commit_size);
        asan_unpoison_memory_region(base, ARENA_HEADER_SIZE);

        return arena;
}

struct arena *arena_alloc(void)
{
        struct arena_config config = {
                .reserve_size = ARENA_DEFAULT_RESERVE_SIZE,
                .commit_size = ARENA_DEFAULT_COMMIT_SIZE,
                .flags = ARENA_FLAG_NONE,
        };
        return arena_alloc_from_config(&config);
}

void arena_release(struct arena *arena)
{
        for (struct arena *n = arena->current, *prev = NULL; n != NULL;
             n = prev) {
                prev = n->prev;
                os_memory_release(n, n->reserved);
        }
}

void *arena_push(struct arena *arena, uint64_t size, uint64_t align)
{
        ASSERT(arena);

        if (size == 0) {
                return NULL;
        }

        struct arena *current = arena->current;
        uint64_t position_prev = align_pow2(current->position, align);
        uint64_t position_post = position_prev + size;

        // Chain, if not enough space
        if (current->reserved < position_post &&
            !(arena->flags & ARENA_FLAG_NO_CHAIN)) {
                struct arena *new_block = NULL;

#ifdef ARENA_USE_FREE_LIST
                // Try to find a free block that is big enough to fit the new allocation
                struct arena *prev_block;

                for (new_block = arena->free_last, prev_block = NULL;
                     new_block != NULL;
                     prev_block = new_block, new_block = new_block->prev) {
                        if (new_block->reserved >= align_pow2(size, align)) {
                                if (prev_block) {
                                        prev_block->prev = new_block->prev;
                                } else {
                                        arena->free_last = new_block->prev;
                                }

                                arena->free_size -= new_block->reserved_size;
                                asan_unpoison_memory_region(
                                        (uint8_t *)new_block +
                                                ARENA_HEADER_SIZE,
                                        new_block->reserved_size -
                                                ARENA_HEADER_SIZE);
                                break;
                        }
                }
#endif

                if (!new_block) {
                        uint64_t reserved_size = current->reserved_size;
                        uint64_t commit_size = current->committed_size;

                        if (size + ARENA_HEADER_SIZE > reserved_size) {
                                reserved_size = align_pow2(
                                        size + ARENA_HEADER_SIZE, align);
                                commit_size = align_pow2(
                                        size + ARENA_HEADER_SIZE, align);
                        }
                        struct arena_config config = {
                                .reserve_size = reserved_size,
                                .commit_size = commit_size,
                                .flags = ARENA_FLAG_NONE,
                        };
                        new_block = arena_alloc_from_config(&config);
                }

                new_block->base_position =
                        current->base_position + current->reserved;
                new_block->prev = arena->current;
                arena->current = new_block;
                current = new_block;
                position_prev = align_pow2(current->position, align);
                position_post = position_prev + size;
                ASSERT(position_post <= current->reserved);
        }

        // Commit new pages, if needed
        if (current->commit < position_post) {
                uint64_t commit_post_aligned =
                        position_post + current->committed_size - 1;

                commit_post_aligned -=
                        commit_post_aligned % current->committed_size;
                uint64_t commit_post_clamped =
                        clamp_top(commit_post_aligned, current->reserved);
                uint64_t commit_size = commit_post_clamped - current->commit;
                uint8_t *commit_ptr = (uint8_t *)current + current->commit;

                os_memory_commit(commit_ptr, commit_size);
                current->commit = commit_post_clamped;
        }

        // Push onto current block
        void *result = NULL;

        if (current->commit >= position_post) {
                result = ((uint8_t *)current) + position_prev;
                current->position = position_post;
                asan_unpoison_memory_region(result, size);
        }

        // Panic on failure
        if (!result) {
                FAIL_MSG("Arena allocation failed");
        }

        return result;
}

char *arena_push_cstr(struct arena *arena, const char *cstr)
{
        ASSERT(arena);

        size_t length = strlen(cstr);
        char *dest = arena_push_array(arena, char, length + 1);
        strncpy(dest, cstr, length + 1);
        return dest;
}

char *arena_push_cstr_fmt(struct arena *arena, const char *fmt, ...)
{
        ASSERT(arena);

        va_list args;
        va_start(args, fmt);
        char *result = arena_push_cstr_fmt_va(arena, fmt, args);
        va_end(args);
        return result;
}

char *arena_push_cstr_fmt_va(struct arena *arena, const char *fmt, va_list args)
{
        ASSERT(arena);

        char temp[1024];
        int length = snprintf(temp, sizeof(temp), fmt, args);
        if (length < 0) {
                FAIL_MSG("Failed to format string");
        }
        char *dest = arena_push_array(arena, char, (uint64_t)length + 1);
        strncpy(dest, temp, (uint64_t)length + 1);
        return dest;
}

uint64_t arena_position(struct arena *arena)
{
        ASSERT(arena);

        struct arena *current = arena->current;
        return current->base_position + current->position;
}

void arena_pop_to(struct arena *arena, uint64_t position)
{
        uint64_t big_position = clamp_bottom(ARENA_HEADER_SIZE, position);
        struct arena *current = arena->current;

#ifdef ARENA_USE_FREE_LIST
        for (struct arena *prev = NULL; current->base_position >= big_position;
             current = prev) {
                prev = current->prev;
                current->position = ARENA_HEADER_SIZE;
                arena->free_size += current->reserved_size;
                current->prev = arena->free_last;
                arena->free_last = current;
                asan_poison_memory_region(
                        (uint8_t *)current + ARENA_HEADER_SIZE,
                        current->reserved_size - ARENA_HEADER_SIZE);
        }
#else
        for (struct arena *prev = NULL; current->base_position >= big_position;
             current = prev) {
                prev = current->prev;
                os_memory_release(current, current->reserved);
        }
#endif

        arena->current = current;
        uint64_t new_position = big_position - current->base_position;

        ASSERT(new_position <= current->position);
        asan_poison_memory_region((uint8_t *)current + new_position,
                                  (current->position - new_position));
        current->position = new_position;
}

void arena_clear(struct arena *arena)
{
        arena_pop_to(arena, 0);
}

void arena_pop(struct arena *arena, uint64_t size)
{
        uint64_t position_old = arena_position(arena);
        uint64_t position_new = position_old;
        if (size < position_old) {
                position_new = position_old - size;
        }
        arena_pop_to(arena, position_new);
}

void *arena_get_base(struct arena *arena)
{
        return (uint8_t *)arena + ARENA_HEADER_SIZE;
}

struct arena_temp arena_temp_begin(struct arena *arena)
{
        uint64_t position = arena_position(arena);
        struct arena_temp temp = {
                .arena = arena,
                .position = position,
        };
        return temp;
}

void arena_temp_end(struct arena_temp temp)
{
        arena_pop_to(temp.arena, temp.position);
}

static THREAD_LOCAL struct arena *s_scratch_arenas[2];

static void set_scratch_arena(int index, struct arena *arena)
{
        ASSERT(index >= 0 && index < (int)ARRAY_COUNT(s_scratch_arenas));
        s_scratch_arenas[index] = arena;
}

static struct arena *scratch_arena(int index)
{
        ASSERT(index >= 0 && index < (int)ARRAY_COUNT(s_scratch_arenas));
        return s_scratch_arenas[index];
}

void arena_scratch_alloc(void)
{
        for (int i = 0; i < ARRAY_COUNT(s_scratch_arenas); i++) {
                if (!scratch_arena(i)) {
                        set_scratch_arena(i, arena_alloc());
                }
        }
}

void arena_scratch_release(void)
{
        for (int i = 0; i < ARRAY_COUNT(s_scratch_arenas); i++) {
                if (scratch_arena(i)) {
                        arena_release(scratch_arena(i));
                        set_scratch_arena(i, NULL);
                }
        }
}

struct arena_temp arena_scratch_begin(struct arena **conflicts,
                                      int conflictCount)
{
        struct arena_temp scratch = { 0 };
        for (int i = 0; i < ARRAY_COUNT(s_scratch_arenas); i++) {
                int is_conflicting = 0;
                for (int j = 0; j < conflictCount; j++) {
                        struct arena *conflict = conflicts[j];
                        if (scratch_arena(i) == conflict) {
                                is_conflicting = 1;
                                break;
                        }
                }
                if (is_conflicting == 0) {
                        scratch.arena = scratch_arena(i);
                        scratch.position = scratch.arena->position;
                        break;
                }
        }
        return scratch;
}

void arena_scratch_end(struct arena_temp scratch)
{
        arena_temp_end(scratch);
}

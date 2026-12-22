
/*
 *  Memory fill functions: memset, memory_fill, memory_fill_16, memory_fill_32
 *  Martin Kopka 2026
 *
 *  API description in utils/memory.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/memory.h"
#include "memory-internal.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

static void* __memory_fill(void *destination, uint8_t value, uint32_t size);
static inline uint8_t* __memory_fill_8(uint8_t *destination, uint8_t value, uint32_t count);
static __memory_word_t* __memory_fill_32(__memory_word_t *destination, uint32_t value, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// standard memset: sets len bytes at dest to the low byte of val
// returns dest; always uses the CPU implementation, an application replacement of memory_fill() does not affect it
void* memset(void *dest, int val, size_t len) {

    __memory_fill(dest, (uint8_t)val, (uint32_t)len);
    return dest;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// sets size bytes at destination to value
// returns a pointer past the last byte written (destination + size)
// weak: may be replaced by the application (e.g. with a DMA version), memset() is not affected
__attribute__((weak))
void* memory_fill(void *destination, uint8_t value, uint32_t size) {

    return __memory_fill(destination, value, size);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// sets count 16-bit elements at destination to value, destination must be 2-byte aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
__attribute__((weak))
uint16_t* memory_fill_16(uint16_t *destination, uint16_t value, uint32_t count) {

    if (count == 0) return destination;

    // if destination not aligned to 32bit boundary, one 16bit fill is enough to align it
    if ((uintptr_t)destination & 0b10) {

        *destination++ = value;
        count--;
    }

    uint32_t four_byte_value = ((uint32_t)value << 16) | ((uint32_t)value <<  0);   // spread the 16bit value across 4 bytes
    uint32_t aligned_word_count = count >> 1;  // mask out low size bit to get a 4byte aligned size. count = size/2

    // fill the aligned chunk 4 bytes at a time.
    destination = (uint16_t*)__memory_fill_32((__memory_word_t*)destination, four_byte_value, aligned_word_count);

    if (count > (aligned_word_count << 1)) *destination++ = value;

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// sets count 32-bit elements at destination to value, destination must be 4-byte aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
__attribute__((weak, optimize("no-tree-loop-distribute-patterns")))
uint32_t* memory_fill_32(uint32_t *destination, uint32_t value, uint32_t count) {

    return (uint32_t*)(__memory_fill_32((__memory_word_t*)destination, value, count));
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// 16K memory fill test on Cortex-M0+ at 133 MHz
// per byte for loop:               Os-739us, O3-154us
// merge aligned blocks (current)   Os-78us,  03-78us (9.5x/2x faster compared to baseline)

__attribute__((optimize("no-tree-loop-distribute-patterns")))
static void* __memory_fill(void *destination, uint8_t value, uint32_t size) {

    // do not bother aligning small sizes. Do the whole thing one byte at a time
    if (size < 16) destination = (void*)__memory_fill_8((uint8_t*)destination, value, size);
    else {

        uint32_t leading_size = 4 - ((uintptr_t)destination & 0b11); // number of bytes before the next 32bit-aligned address

        // start address not aligned, fill 1 to 3 leading bytes separately (move up to the next aligned address)
        if (leading_size != 4) {

            destination = (void*)__memory_fill_8((uint8_t*)destination, value, leading_size);
            size -= leading_size;
        }

        uint32_t four_byte_value = ((uint32_t)value << 24)  // spread the 8bit value across 4 bytes
                                 | ((uint32_t)value << 16)
                                 | ((uint32_t)value <<  8)
                                 | ((uint32_t)value <<  0);
        uint32_t aligned_word_count = size >> 2;  // mask out low 2 size bits to get a 4byte aligned size. count = size/4

        // fill the aligned chunk 4 bytes at a time.
        destination = (void*)__memory_fill_32((__memory_word_t*)destination, four_byte_value, aligned_word_count);

        // previous fill landed on a 32bit aligned address, if the end address is not aligned, do the rest one byte at a time
        uint32_t trailing_size = size & 0b11;
        if (trailing_size > 0) destination = (void*)__memory_fill_8((uint8_t*)destination, value, trailing_size);
    }

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

__attribute__((optimize("no-tree-loop-distribute-patterns")))
static inline uint8_t* __memory_fill_8(uint8_t *destination, uint8_t value, uint32_t count) {

    if (count == 0) return destination;

    uint8_t *end_address = destination + count;

    do {

        *destination++ = value;

    } while (destination != end_address);

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory fill test on Cortex-M0+ at 133 MHz
// for loop:                    Os-277us, O3-138us
// early return and while       Os-215us, O3-138us
// do while                     Os-154us, O3-123us
// vectorized 4 words           Os-92us,  O3-100us
// stmia assembly (see below)   Os-62us,  03-52us
// vectorized 8 words (current) Os-77us,  03-77us (3.6x/1.8x faster compared to baseline)

// this benefits from optimization because it handles all aligned blocks
__attribute__((optimize("no-tree-vectorize")))
static __memory_word_t* __memory_fill_32(__memory_word_t *destination, uint32_t value, uint32_t count) {

    __memory_word_t *end_vectorized = destination + (count & ~0b111);
    __memory_word_t *end_address    = destination + count;

    // do 8 stores (32bytes) per iteration to reduce loop overhead
    if (count >= 8) {
        do {
            destination[0] = value;
            destination[1] = value;
            destination[2] = value;
            destination[3] = value;
            destination[4] = value;
            destination[5] = value;
            destination[6] = value;
            destination[7] = value;
            destination += 8;

        } while (destination != end_vectorized);
    }

    // if count is not a multiple of 8, the rest needs to be done one word at a time
    if (destination != end_address) {
        do {
            *destination++ = value;

        } while (destination != end_address);
    }

    return destination;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

// leaving this is in case it ends up being useful someday
// this uses stmia instead of multiple stores, inline assembly is needed because the compiler otherwise refuses to use 4 different registers for value
// this ends up being slightly faster on Cortey-M0+. However, this implementation was not used because the compexity is not worth it for a universal utility library.
/*__attribute__((weak, optimize("no-tree-vectorize")))
uint32_t* memory_fill_32(uint32_t *destination, uint32_t value, uint32_t count) {

    uint32_t *end_vectorized = destination + (count & ~0b11);
    uint32_t *end_address    = destination + count;

#if defined(__ARM_ARCH_6M__) // Cortex-M0/M0+ (Thumb-1 only)
    if (count >= 4) {

        register uint32_t a __asm__("r3") = value;
        register uint32_t b __asm__("r4") = value;
        register uint32_t c __asm__("r5") = value;
        register uint32_t d __asm__("r6") = value;

        do {
            __asm__ volatile ("stmia %0!, {r3, r4, r5, r6}"
                                : "+l"(destination)
                                : "r"(a), "r"(b), "r"(c), "r"(d)
                                : "memory");

        } while (destination != end_vectorized);
    }
#else   // let the compiler do some clever stuff with fancy instructions on different cores
    if (count >= 4) {

        do {

            destination[0] = value;
            destination[1] = value;
            destination[2] = value;
            destination[3] = value;
            destination += 4;

        } while (destination != end_vectorized);
    }
#endif

    if (destination != end_address) {

        do {

            *destination++ = value;

        } while (destination != end_address);
    }

    return destination;
}*/

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

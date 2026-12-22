
/*
 *  Memory copy functions: memcpy, memmove, memory_copy, memory_copy_16, memory_copy_32
 *  Martin Kopka 2026
 *
 *  API description in utils/memory.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/memory.h"
#include "memory-internal.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

static void* __memory_copy(void *destination, const void *source, uint32_t size);
static uint8_t* __memory_copy_8(uint8_t *destination, const uint8_t *source, uint32_t count);
static uint8_t* __memory_copy_8_reverse(uint8_t *destination, const uint8_t *source, uint32_t count);
static __memory_halfword_t* __memory_copy_16(__memory_halfword_t *destination, const __memory_halfword_t *source, uint32_t count);
static uint32_t* __memory_copy_32(__memory_word_t *destination, const __memory_word_t *source, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// standard memcpy: copies count bytes from src to dest, the blocks must not overlap (use memmove() for overlapping blocks)
// returns dest; always uses the CPU implementation, an application replacement of memory_copy() does not affect it
void* memcpy(void* restrict dest, const void* restrict src, size_t count) {

    __memory_copy(dest, src, count);
    return dest;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// standard memmove: copies count bytes from src to dest, the blocks may overlap
// if dest starts inside the source block, the copy runs backwards one byte at a time (slower), otherwise the fast forward copy is used
// returns dest
void* memmove(void* dest, const void* src, size_t count) {

    if (dest == src) return dest;   // same buffer, nothing to move

    // destination starts inside the source block: copy backwards, otherwise forward is always safe
    if (((uintptr_t)dest - (uintptr_t)src) < count) __memory_copy_8_reverse((uint8_t*)dest, (const uint8_t*)src, (uint32_t)count);
    else __memory_copy((void*)dest, (const void*)src, (uint32_t)count);

    return dest;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// copies size bytes from source to destination, the blocks must not overlap (use memmove() for overlapping blocks)
// returns a pointer past the last byte written (destination + size)
// weak: may be replaced by the application (e.g. with a DMA version), memcpy() and memmove() are not affected
__attribute__((weak))
void* memory_copy(void *destination, const void *source, uint32_t size) {

    return __memory_copy(destination, source, size);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// copies count 16-bit elements from source to destination, both pointers must be 2-byte aligned, the blocks must not overlap
// copies 4 bytes at a time if both pointers have the same 4-byte alignment, 2 bytes at a time otherwise
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
__attribute__((weak))
uint16_t* memory_copy_16(uint16_t* destination, const uint16_t *source, uint32_t count) {

    if (count == 0) return destination;

    // pointers differ in their 32-bit alignment: they can never be word-aligned together, copy halfwords only
    if (((uintptr_t)destination ^ (uintptr_t)source) & 0b10) return (uint16_t*)__memory_copy_16((__memory_halfword_t*)destination, (const __memory_halfword_t*)source, count);

    // if destination not aligned to 32bit boundary, one 16bit copy is enough to align it
    if ((uintptr_t)destination & 0b10) {

        *destination++ = *source++;
        count--;
    }

    uint32_t aligned_word_count = count >> 1;  // mask out low size bit to get a 4byte aligned size. count = size/2

    // copy the aligned chunk 4 bytes at a time.
    if (aligned_word_count > 0) destination = (uint16_t*)__memory_copy_32((__memory_word_t*)destination, (const __memory_word_t*)source, aligned_word_count);
    source += aligned_word_count << 1;  // the source pointer is not advanced by the copy above

    // copy the trailing halfword if necessary
    if (count > (aligned_word_count << 1)) *destination++ = *source;

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// copies count 32-bit elements from source to destination, both pointers must be 4-byte aligned, the blocks must not overlap
// skips all alignment checks, the fastest copy for blocks known to be aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
__attribute__((weak))
uint32_t* memory_copy_32(uint32_t* destination, const uint32_t *source, uint32_t count) {

    if (count == 0) return destination;
    return __memory_copy_32((__memory_word_t*)destination, (const __memory_word_t*)source, count);
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// 16K memory copy test on Cortex-M0+ at 133 MHz
// for loop per byte    Os-1230us, O3-986us
// vectorized 4 bytes   Os-647us,  O3-647us
// dispatch aligned     Os-89us,   Os-89us (13.8x/11x compared to baseline)

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static void* __memory_copy(void *destination, const void *source, uint32_t size) {

    uint8_t       *dst = (uint8_t*)destination;
    const uint8_t *src = (const uint8_t*)source;

    if (size == 0) return destination;

    uint32_t alignment_difference = ((uintptr_t)dst ^ (uintptr_t)src) & 0b11;

    // do not bother aligning small sizes. Do the whole thing one byte at a time
    // if the alignment difference is odd, the two addresses can never be aligned together - byte copy only
    if ((size < 16) || (alignment_difference & 1)) return __memory_copy_8(dst, src, size);

    // if the alignment is off by 2 bytes, aligning to 32bits is not possible. However, alignment to 16 and copying 2 bytes at a time is.
    if (alignment_difference == 2) {

        // addresses are odd, one byte copy is needed to make them even (16bit aligned)
        if ((uintptr_t)dst & 1) {

            *dst++ = *src++;
            size--;
        }

        // copy the aligned block 2 bytes at a time
        uint32_t halfword_count = size >> 1;
        dst = (uint8_t*)__memory_copy_16((__memory_halfword_t*)dst, (const __memory_halfword_t*)src, halfword_count);
        src += halfword_count << 1;

        // the end address is not aligned, copy the remaining byte
        if (size & 1) *dst++ = *src;

        return dst;
    }

    // else addresses can be aligned to 4 bytes (if not aligned already), copy 1 to 3 leading bytes separately
    uint32_t leading_size = (4 - ((uintptr_t)dst & 0b11)) & 0b11;   // 0 if already aligned

    if (leading_size != 0) {

        dst = __memory_copy_8(dst, src, leading_size);
        src += leading_size;
        size -= leading_size;
    }

    // copy the aligned block 4 bytes at a time
    uint32_t word_count = size >> 2;
    dst = (uint8_t*)__memory_copy_32((__memory_word_t*)dst, (const __memory_word_t*)src, word_count);
    src += word_count << 2;

    // previous copy landed on a 32bit aligned address, if the end address is not aligned, copy the rest one byte at a time
    uint32_t trailing_size = size & 0b11;
    if (trailing_size != 0) dst = __memory_copy_8(dst, src, trailing_size);

    return dst;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static uint8_t* __memory_copy_8(uint8_t *destination, const uint8_t *source, uint32_t count) {

    uint8_t *end_address = destination + count;
    uint8_t *end_vectorized = destination + (count & ~0b111);

    if (count >= 8) {

        do {
            destination[0] = source[0];
            destination[1] = source[1];
            destination[2] = source[2];
            destination[3] = source[3];
            destination[4] = source[4];
            destination[5] = source[5];
            destination[6] = source[6];
            destination[7] = source[7];
            destination += 8;
            source += 8;

        } while (destination != end_vectorized);
    }

    // 4 to 7 bytes left: move 4 of them in one block, the tail then handles at most 3
    if ((uint32_t)(end_address - destination) >= 4) {

        destination[0] = source[0];
        destination[1] = source[1];
        destination[2] = source[2];
        destination[3] = source[3];
        destination += 4;
        source += 4;
    }

    // if count is not a multiple, the rest needs to be done one byte at a time
    if (destination != end_address) {

        do {

            *destination++ = *source++;

        } while (destination != end_address);
    }

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static uint8_t* __memory_copy_8_reverse(uint8_t *destination, const uint8_t *source, uint32_t count) {

    uint8_t *start_address = destination;
    uint8_t *start_vectorized = destination + (count & 0b111);  // the 8-byte blocks end here, the remaining 0 to 7 bytes are at the start

    // start one past the last byte of both blocks and move downwards
    destination += count;
    source += count;

    if (count >= 8) {

        do {
            destination -= 8;
            source -= 8;
            destination[7] = source[7];
            destination[6] = source[6];
            destination[5] = source[5];
            destination[4] = source[4];
            destination[3] = source[3];
            destination[2] = source[2];
            destination[1] = source[1];
            destination[0] = source[0];

        } while (destination != start_vectorized);
    }

    // 4 to 7 bytes left: move 4 of them in one block, the tail then handles at most 3
    if ((uint32_t)(destination - start_address) >= 4) {

        destination -= 4;
        source -= 4;
        destination[3] = source[3];
        destination[2] = source[2];
        destination[1] = source[1];
        destination[0] = source[0];
    }

    // the remaining 0 to 3 bytes, one byte at a time
    while (destination != start_address) *--destination = *--source;

    return (start_address + count);     // end of the destination, same as the forward copy
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static __memory_halfword_t* __memory_copy_16(__memory_halfword_t *destination, const __memory_halfword_t *source, uint32_t count) {

    __memory_halfword_t *end_address = destination + count;
    __memory_halfword_t *end_vectorized = destination + (count & ~0b111);

    if (count >= 8) {

        do {
            destination[0] = source[0];
            destination[1] = source[1];
            destination[2] = source[2];
            destination[3] = source[3];
            destination[4] = source[4];
            destination[5] = source[5];
            destination[6] = source[6];
            destination[7] = source[7];
            destination += 8;
            source += 8;

        } while (destination != end_vectorized);
    }

    // 4 to 7 halfwords left: move 4 of them in one block, the tail then handles at most 3
    if ((uint32_t)(end_address - destination) >= 4) {

        destination[0] = source[0];
        destination[1] = source[1];
        destination[2] = source[2];
        destination[3] = source[3];
        destination += 4;
        source += 4;
    }

    // if count is not a multiple, the rest needs to be done one halfword at a time
    if (destination != end_address) {

        do {

            *destination++ = *source++;

        } while (destination != end_address);
    }

    return destination;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory copy test on Cortex-M0+ at 133 MHz
// vectorized 4 words           Os-162us,  O3-170us
// vectorized 8 words           Os-142us,  O3-204us
// asm ldmia stmia              Os-100us,  Os-100us
// asm ldmia stmia 2x           Os-89us,   Os-89us

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static uint32_t* __memory_copy_32(__memory_word_t *destination, const __memory_word_t *source, uint32_t count) {

    __memory_word_t *end_address = destination + count;

#if defined(__ARM_ARCH_6M__) // Cortex-M0/M0+ (Thumb-1 only)

    __memory_word_t *end_vectorized = destination + (count & ~0b111);

    if (count >= 8) {

        do {
            // the ldmia/stmia (load/store multiple increment after) combo does 4 words (16 bytes) in 10 cycles while advancing the pointers at the same time
            // needs inline assembly because GCC otherwise refuses to use it in this case
            __asm__ volatile (
            "ldmia %[src]!, {r3, r4, r5, r6} \n\t"
            "stmia %[dst]!, {r3, r4, r5, r6} \n\t"
            "ldmia %[src]!, {r3, r4, r5, r6} \n\t"
            "stmia %[dst]!, {r3, r4, r5, r6}"
            : [src] "+l"(source), [dst] "+l"(destination)    // outputs: both pointers are read and advanced
            :                                                // inputs: none
            : "r3", "r4", "r5", "r6", "memory");             // clobbers: registers overwritten, memory read and written

        } while (destination != end_vectorized);
    }

    // 4 to 7 words left: move 4 of them in one block, the tail then handles at most 3
    if ((uint32_t)(end_address - destination) >= 4) {

        __asm__ volatile (
        "ldmia %[src]!, {r3, r4, r5, r6} \n\t"
        "stmia %[dst]!, {r3, r4, r5, r6}"
        : [src] "+l"(source), [dst] "+l"(destination)
        :
        : "r3", "r4", "r5", "r6", "memory");
    }
#else   // let the compiler do some clever stuff with fancy instructions on other cores

    __memory_word_t *end_vectorized = destination + (count & ~0b11);

    if (count >= 4) {

        do {

            destination[0] = source[0];
            destination[1] = source[1];
            destination[2] = source[2];
            destination[3] = source[3];
            destination += 4;
            source += 4;

        } while (destination != end_vectorized);
    }
#endif

    // if count is not a multiple, the rest needs to be done one word at a time
    if (destination != end_address) {

        do {

            *destination++ = *source++;

        } while (destination != end_address);
    }

    return destination;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

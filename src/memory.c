#include "utils/memory.h"


typedef uint32_t __attribute__((may_alias)) __memory_word_t;        // 32-bit word that may alias any other type; used for word-wide access to byte and halfword buffers
typedef uint16_t __attribute__((may_alias)) __memory_halfword_t;

//==== MEMORY COMPARE FUNCTIONS ==================================================================================================================================

static uint32_t __memory_compare_find_difference_8(const uint8_t *buffer_a, const uint8_t *buffer_b, uint32_t count);
static uint32_t __memory_compare_find_difference_16(const __memory_halfword_t *buffer_a, const __memory_halfword_t *buffer_b, uint32_t count);
static uint32_t __memory_compare_find_difference_32(const __memory_word_t *buffer_a, const __memory_word_t *buffer_b, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

int memcmp(const void *str1, const void *str2, size_t count) {

    return ((int)memory_compare_search(str1, str2, (uint32_t)count));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

bool memory_compare_equal(const void *buffer_a, const void *buffer_b, uint32_t size) {

    return (memory_compare_find_difference(buffer_a, buffer_b, size) == size);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

int32_t memory_compare_search(const void *buffer_a, const void *buffer_b, uint32_t size) {

    uint32_t index = memory_compare_find_difference(buffer_a, buffer_b, size);

    if (index == size) return 0;
    else return ((((const uint8_t*)buffer_a)[index] > ((const uint8_t*)buffer_b)[index]) ? 1 : -1);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory compare test (same buffers) on Cortex-M0+ at 133 MHz
// for loop per byte:               Os-1478us, O3-1232us
// do while per byte                Os-1230us,
// do while per byte, inverted off  Os-1100us,
// do while 16bit aligned, inverted Os-616us, O3-555us
// do while 32bit                   Os-339us, O3-339us
// do while 32bit, offset iterator  Os-308us, O3-308us
// inverted offset                  Os-308us, O3-277us (4.8x/4.4x compared to baseline)

uint32_t memory_compare_find_difference(const void *buffer_a, const void *buffer_b, uint32_t size) {

    const uint8_t *buf_a = (const uint8_t*)buffer_a;    // cast to avoid warnings about void* arithmetic
    const uint8_t *buf_b = (const uint8_t*)buffer_b;
    uint32_t remaining_size = size;                         // do not lose the original size so we can resolve the final offset later

    if (size == 0) return 0;

    uint32_t alignment_difference = ((uintptr_t)buf_a ^ (uintptr_t)buf_b) & 0b11;

    // do not bother aligning small sizes. Do the whole thing one byte at a time
    // if the two buffers have different alignments and the difference is odd, we need to check the whole thing one byte at a time - very sad :(
    if ((size < 16) || (alignment_difference & 1)) return __memory_compare_find_difference_8(buf_a, buf_b, size);

    // if the alignment is off by 2 bytes, aligning to 32bits is not possible. However, alignment to 16 and checking 2 bytes at a time is.
    else if (alignment_difference == 2) {

        // addresses are odd, one byte compare is needed to make them even (16bit aligned)
        if ((uintptr_t)buf_a & 1) {

            // check the first bytes and return if difference was found there
            if (__memory_compare_find_difference_8(buf_a, buf_b, 1) == 0) return 0;

            buf_a++;
            buf_b++;
            remaining_size--;
        }

        // compare the aligned block 2 bytes at a time
        uint32_t aligned_size = remaining_size & ~0b1; // mask out the low bit
        uint32_t index = __memory_compare_find_difference_16((const __memory_halfword_t*)buf_a, (const __memory_halfword_t*)buf_b, aligned_size >> 1) << 1;   // multiply by 2

        // a halfword differs: locate the exact byte within it (the byte loop always stops within the 2 bytes). Return leading bytes + aligned halfword index*2 + exact byte within a word
        if (index != aligned_size) return ((size - remaining_size) + index + __memory_compare_find_difference_8(buf_a + index, buf_b + index, 2));

        remaining_size -= aligned_size;
        if (remaining_size == 0) return size;   // end is aligned and no difference was found

        // previous compare landed on a 16bit aligned address, if the end address is not aligned, do the remaining byte separately
        buf_a += aligned_size;
        buf_b += aligned_size;
        return ((size - remaining_size) + __memory_compare_find_difference_8(buf_a, buf_b, 1)); // bytes checked so far + returned index
    }

    // else addresses can be aligned to 4bytes (if not aligned already)
    uint32_t leading_size = 4 - ((uintptr_t)buf_a & 0b11);  // number of bytes before the next 32bit-aligned address

    // start address not aligned, compare 1 to 3 leading bytes separately (move up to the next aligned address)
    if (leading_size != 4) {

        uint32_t index = __memory_compare_find_difference_8(buf_a, buf_b, leading_size);
        if (index != leading_size) return index;

        buf_a += leading_size;
        buf_b += leading_size;
        remaining_size -= leading_size;
    }

    // compare the aligned block 4 bytes at a time
    uint32_t aligned_size = remaining_size & ~0b11; // mask out the low 2 bits
    uint32_t index = __memory_compare_find_difference_32((const __memory_word_t*)buf_a, (const __memory_word_t*)buf_b, aligned_size >> 2) << 2;   // multiply by 4

    // a word differs: locate the exact byte within it (the byte loop always stops within the 4 bytes). Return leading bytes + aligned word index*4 + exact byte within a word
    if (index != aligned_size) return ((size - remaining_size) + index + __memory_compare_find_difference_8(buf_a + index, buf_b + index, 4));

    remaining_size -= aligned_size;
    if (remaining_size == 0) return size;   // end is aligned and no difference was found

    // previous compare landed on a 32bit aligned address, if the end address is not aligned, do the rest one byte at a time
    buf_a += aligned_size;
    buf_b += aligned_size;
    return ((size - remaining_size) + __memory_compare_find_difference_8(buf_a, buf_b, remaining_size)); // bytes checked so far + returned index
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_compare_find_difference_8(const uint8_t *buffer_a, const uint8_t *buffer_b, uint32_t count) {

    // set the pointers at the ends and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset++ updates the sign flag itself)
    buffer_a = buffer_a + count;
    buffer_b = buffer_b + count;
    int32_t offset = -(int32_t)count;

    do {
        if (buffer_a[offset] != buffer_b[offset]) break;

        offset += 1;

    } while (offset < 0);

    return (count - (uint32_t)(-offset));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_compare_find_difference_16(const __memory_halfword_t *buffer_a, const __memory_halfword_t *buffer_b, uint32_t count) {

    // set the pointers at the ends and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 2 updates the sign flag itself)
    buffer_a = buffer_a + count;
    buffer_b = buffer_b + count;
    int32_t offset = -(int32_t)(count << 1);

    // force GCC to not create another iterator and work with the offset directly
    // otherwise, the iterator must be converted to offset using lsls each iteration (multiplied by 2)
    do {
        __memory_halfword_t value_a = *(const __memory_halfword_t*)(((const uint8_t*)buffer_a) + offset);
        __memory_halfword_t value_b = *(const __memory_halfword_t*)(((const uint8_t*)buffer_b) + offset);
        if (value_a != value_b) break;

        offset += 2;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 1));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_compare_find_difference_32(const __memory_word_t *buffer_a, const __memory_word_t *buffer_b, uint32_t count) {

    // set the pointers at the ends and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 4 updates the sign flag itself)
    buffer_a = buffer_a + count;
    buffer_b = buffer_b + count;
    int32_t offset = -(int32_t)(count << 2);

    // force GCC to not create another iterator and work with the offset directly
    // otherwise, the iterator must be converted to offset using lsls each iteration (multiplied by 4)
    do {
        __memory_word_t value_a = *(const __memory_word_t*)(((const uint8_t*)buffer_a) + offset);
        __memory_word_t value_b = *(const __memory_word_t*)(((const uint8_t*)buffer_b) + offset);
        if (value_a != value_b) break;

        offset += 4;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 2));
}

//==== MEMORY FILL FUNCTIONS =====================================================================================================================================

static void* __memory_fill(void *destination, uint8_t value, uint32_t size);
static inline uint8_t* __memory_fill_8(uint8_t *destination, uint8_t value, uint32_t count);
static __memory_word_t* __memory_fill_32(__memory_word_t *destination, uint32_t value, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

void* memset(void *dest, int val, size_t len) {

    __memory_fill(dest, (uint8_t)val, (uint32_t)len);
    return dest;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// weak to make it application-overridable with a DMA version
// implementation hidden by a wrapper to avoid memset being overriden by a DMA based version (compiler may call it even before DMA is initialized)
__attribute__((weak))
void* memory_fill(void *destination, uint8_t value, uint32_t size) {

    return __memory_fill(destination, value, size);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// weak to make it application-overridable with a DMA version
__attribute__((weak))
uint16_t* memory_fill_16(uint16_t *destination, uint16_t value, uint32_t count) {

    if (count == 0) return destination;

    // odd address does not make a valid uint16_t pointer anyways so no need to check bit 0
    // if someone somehow calls this with an invalid pointer, just let them experience the HardFault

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

// weak to make it application-overridable with a DMA version
// implementation hidden by a wrapper to avoid memset being overriden by a DMA based version (compiler may call it even before DMA is initialized)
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

//================================================================================================================================================================

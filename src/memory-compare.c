
/*
 *  Memory compare functions: memcmp, memory_compare_equal, memory_compare_search, memory_compare_find_difference
 *  Martin Kopka 2026
 *
 *  API description in utils/memory.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/memory.h"
#include "memory-internal.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

static uint32_t __memory_compare_find_difference_8(const uint8_t *buffer_a, const uint8_t *buffer_b, uint32_t count);
static uint32_t __memory_compare_find_difference_16(const __memory_halfword_t *buffer_a, const __memory_halfword_t *buffer_b, uint32_t count);
static uint32_t __memory_compare_find_difference_32(const __memory_word_t *buffer_a, const __memory_word_t *buffer_b, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// standard memcmp: compares count bytes, the bytes are compared as unsigned values
// returns < 0 if the first differing byte is lower in str1, > 0 if it is higher, 0 if the blocks are equal
int memcmp(const void *str1, const void *str2, size_t count) {

    return ((int)memory_compare_search(str1, str2, (uint32_t)count));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// returns true if the first size bytes of both blocks are equal
bool memory_compare_equal(const void *buffer_a, const void *buffer_b, uint32_t size) {

    return (memory_compare_find_difference(buffer_a, buffer_b, size) == size);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// compares size bytes, the bytes are compared as unsigned values (useful for sorting and binary search)
// returns -1 if the first differing byte is lower in buffer_a, 1 if it is higher, 0 if the blocks are equal
int32_t memory_compare_search(const void *buffer_a, const void *buffer_b, uint32_t size) {

    uint32_t index = memory_compare_find_difference(buffer_a, buffer_b, size);

    if (index == size) return 0;
    else return ((((const uint8_t*)buffer_a)[index] > ((const uint8_t*)buffer_b)[index]) ? 1 : -1);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory compare test (same buffers) on Cortex-M0+ at 133 MHz
// for loop per byte                Os-1478us, O3-1232us
// do while per byte                Os-1230us,
// do while per byte, inverted off  Os-1100us,
// do while 16bit aligned, inverted Os-616us, O3-555us
// do while 32bit                   Os-339us, O3-339us
// do while 32bit, offset iterator  Os-308us, O3-308us
// inverted offset                  Os-308us, O3-277us (4.8x/4.4x compared to baseline)

// returns the index of the first byte that differs between the two blocks, or size if the blocks are equal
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

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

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

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

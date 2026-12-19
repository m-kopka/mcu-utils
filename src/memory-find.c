
#include "utils/memory.h"
#include "memory-internal.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

static uint32_t __memory_find_different_8(const uint8_t *buffer, uint8_t value, uint32_t count);
static uint32_t __memory_find_different_32(const __memory_word_t *buffer, uint32_t value, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// 16K memory find test on Cortex-M0+ at 133 MHz
// per byte for loop                Os-1230us, O3-983us
// per byte do while + neg offset   Os-862us,  O3-862us
// 32bit do while + neg offset      Os-216us,  O3-216us

uint32_t memory_find_different(const void *buffer, uint8_t value, uint32_t size) {

    const uint8_t *buf = (const uint8_t*)buffer;    // cast to avoid warnings about void* arithmetic

    if (size == 0) return 0;

    // do not bother aligning small sizes. Do the whole thing one byte at a time
    if (size < 16) return __memory_find_different_8(buf, value, size);

    uint32_t remaining_size = size;                         // do not lose the original size so we can resolve the final offset later
    uint32_t leading_size = 4 - ((uintptr_t)buf & 0b11);    // number of bytes before the next 32bit-aligned address

    // start address not aligned, search 1 to 3 leading bytes separately (move up to the next aligned address)
    if (leading_size != 4) {

        uint32_t index = __memory_find_different_8(buf, value, leading_size);
        if (index != leading_size) return index;    // value found

        buf += leading_size;
        remaining_size -= leading_size;
    }

    // search the aligned chunk 4 bytes at a time.
    uint32_t four_byte_value = ((uint32_t)value << 24)  // spread the 8bit value across 4 bytes
                             | ((uint32_t)value << 16)
                             | ((uint32_t)value <<  8)
                             | ((uint32_t)value <<  0);
    uint32_t aligned_size = remaining_size & ~0b11; // mask out the low 2 bits
    uint32_t index = __memory_find_different_32((const __memory_word_t*)buf, four_byte_value, aligned_size >> 2) << 2;  // multiply by 4

    // a word differs: locate the exact byte within it (the byte loop always stops within the 4 bytes). Return leading bytes + aligned word index*4 + exact byte within a word
    if (index != aligned_size) return ((size - remaining_size) + index + __memory_find_different_8(buf + index, value, 4));

    remaining_size -= aligned_size;
    if (remaining_size == 0) return size;   // end is aligned and no difference was found

    // previous compare landed on a 32bit aligned address, if the end address is not aligned, do the rest one byte at a time
    buf += aligned_size;
    return ((size - remaining_size) + __memory_find_different_8(buf, value, remaining_size)); // bytes checked so far + returned index
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_find_different_8(const uint8_t *buffer, uint8_t value, uint32_t count) {

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset++ updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)count;

    do {
        if (buffer[offset] != value) break;

        offset += 1;

    } while (offset < 0);

    return (count - (uint32_t)(-offset));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_find_different_32(const __memory_word_t *buffer, uint32_t value, uint32_t count) {

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 4 updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)(count << 2);

    do {
        __memory_word_t buf_value = *(const __memory_word_t*)(((const uint8_t*)buffer) + offset);
        if (buf_value != value) break;

        offset += 4;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 2));
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

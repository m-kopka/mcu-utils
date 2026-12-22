
/*
 *  Memory search functions: memchr, memory_find, memory_find_16, memory_find_32, memory_find_different
 *  Martin Kopka 2026
 *
 *  API description in utils/memory.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/memory.h"
#include "memory-internal.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

static uint32_t __memory_find_8_8(const uint8_t *buffer, uint8_t value, uint32_t count);
static uint32_t __memory_find_8_32(const __memory_word_t *buffer, uint8_t value, uint32_t count);
static uint32_t __memory_find_16_32(const __memory_word_t *buffer, uint16_t value, uint32_t count);
static uint32_t __memory_find_different_8(const uint8_t *buffer, uint8_t value, uint32_t count);
static uint32_t __memory_find_different_32(const __memory_word_t *buffer, uint32_t value, uint32_t count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// standard memchr: searches the first n bytes for the low byte of c
// returns a pointer to the first matching byte, or a null pointer if not found
void* memchr(const void *str, int c, size_t n) {

    const uint8_t *buf = (const uint8_t*)str;    // cast to avoid warnings about void* arithmetic

    uint32_t index = memory_find(str, (uint8_t)c, (uint32_t)n);
    return (void*)((index != (uint32_t)n) ? buf + index : 0);   // if found, return a pointer to it, else return 0
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory search test on Cortex-M0+ at 133 MHz
// per byte do while + neg offset   Os-862us,  O3-862us
// 32bit do while + neg offset      Os-370us,  O3-370us
// force low_bits in register       Os-308us,  O3-308us

// returns the index of the first byte equal to value, or size if not found
uint32_t memory_find(const void *buffer, uint8_t value, uint32_t size) {

    const uint8_t *buf = (const uint8_t*)buffer;    // cast to avoid warnings about void* arithmetic

    if (size == 0) return 0;

    // do not bother aligning small sizes. Do the whole thing one byte at a time
    if (size < 16) return __memory_find_8_8(buf, value, size);

    uint32_t remaining_size = size;                         // do not lose the original size so we can resolve the final offset later
    uint32_t leading_size = 4 - ((uintptr_t)buf & 0b11);    // number of bytes before the next 32bit-aligned address

    // start address not aligned, search 1 to 3 leading bytes separately (move up to the next aligned address)
    if (leading_size != 4) {

        uint32_t index = __memory_find_8_8(buf, value, leading_size);
        if (index != leading_size) return index;    // value found

        buf += leading_size;
        remaining_size -= leading_size;
    }

    // search the aligned chunk 4 bytes at a time.
    uint32_t aligned_size = remaining_size & ~0b11; // mask out the low 2 bits
    uint32_t index = __memory_find_8_32((const __memory_word_t*)buf, value, aligned_size >> 2) << 2;  // multiply by 4

    // a word contains the same value: locate the exact byte within it (the byte loop always stops within the 4 bytes). Return leading bytes + aligned word index*4 + exact byte within a word
    if (index != aligned_size) return ((size - remaining_size) + index + __memory_find_8_8(buf + index, value, 4));

    remaining_size -= aligned_size;
    if (remaining_size == 0) return size;   // end is aligned and no difference was found

    // previous compare landed on a 32bit aligned address, if the end address is not aligned, do the rest one byte at a time
    buf += aligned_size;
    return ((size - remaining_size) + __memory_find_8_8(buf, value, remaining_size)); // bytes checked so far + returned index
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// returns the index of the first 16-bit element equal to value, or count if not found; buffer must be 2-byte aligned
uint32_t memory_find_16(const uint16_t* buffer, uint16_t value, uint32_t count) {

    if (count == 0) return 0;

    uint32_t remaining_count = count;                   // do not lose the original count so we can resolve the final offset later

    // if destination not aligned to 32bit boundary, one 16bit search is enough to align it
    if ((uintptr_t)buffer & 0b10) {

        if (*buffer++ == value) return 0;
        remaining_count--;
    }

    // tested one halfword with the count of zero and found nothing
    if (remaining_count == 0) return 1;

    uint32_t aligned_count = (remaining_count & ~0b1); // mask out the low bit, divide by 2
    if (aligned_count != 0) {

        uint32_t index = __memory_find_16_32((const __memory_word_t*)buffer, value, aligned_count >> 1) << 1;
        // a word differs: locate the exact halfword within it
        if (index != aligned_count) return ((count - remaining_count) + index + (*(buffer + index) != value)); // if not this halfword, it must be the other one

        if (remaining_count == aligned_count) return count; // nothing found and ended address is aligned, done
        buffer += aligned_count;
    }

    return ((*buffer == value) ? count - 1 : count);   // the last halfword is not aligned, check there
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// returns the index of the first 32-bit element equal to value, or count if not found; buffer must be 4-byte aligned
__attribute__((optimize("no-tree-loop-distribute-patterns")))
uint32_t memory_find_32(const uint32_t* buffer, uint32_t value, uint32_t count) {

    if (count == 0) return 0;

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 4 updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)(count << 2);

    do {
        uint32_t buf_value = *(const uint32_t*)(((const uint8_t*)buffer) + offset);
        if (buf_value == value) break;

        offset += 4;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 2));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// 16K memory search test on Cortex-M0+ at 133 MHz
// per byte for loop                Os-1230us, O3-983us
// per byte do while + neg offset   Os-862us,  O3-862us
// 32bit do while + neg offset      Os-216us,  O3-216us

// returns the index of the first byte not equal to value, or size if all bytes are equal to value
// (e.g. blank check of an erased flash page: memory_find_different(page, 0xff, size) == size)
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
        if (index != leading_size) return index;    // difference found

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

__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_find_8_8(const uint8_t *buffer, uint8_t value, uint32_t count) {

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset++ updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)count;

    do {
        if (buffer[offset] == value) break;

        offset += 1;

    } while (offset < 0);

    return (count - (uint32_t)(-offset));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_find_8_32(const __memory_word_t* buffer, uint8_t value, uint32_t count) {

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 4 updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)(count << 2);

    uint32_t low_bits = 0x01010101u;
    __asm__ ("" : "+r"(low_bits));      // force GCC to keep the constant in a register instead of reloading it every iteration
    const uint32_t mask = value * low_bits;

    do {
        __memory_word_t buf_value = *(const __memory_word_t*)(((const uint8_t*)buffer) + offset);
        uint32_t temp = buf_value ^ mask;                       // matching bytes become 0x00
        if ((temp - low_bits) & ~temp & 0x80808080u) break;  // non-zero if any byte of x is 0x00

        offset += 4;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 2));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// internal function never gets called with the count of 0
__attribute__((optimize("no-tree-loop-distribute-patterns")))
static uint32_t __memory_find_16_32(const __memory_word_t *buffer, uint16_t value, uint32_t count) {

    // set the pointer at the end and make the offset negative
    // exit condition then becomes offset < 0, which removes the compare instruction (offset += 4 updates the sign flag itself)
    buffer = buffer + count;
    int32_t offset = -(int32_t)(count << 2);

    uint32_t low_bits = 0x00010001u;
    __asm__ ("" : "+r"(low_bits));      // keep the constant in a register instead of reloading it every iteration
    const uint32_t mask = value * low_bits;

    do {
        __memory_word_t buf_value = *(const __memory_word_t*)(((const uint8_t*)buffer) + offset);
        uint32_t temp = buf_value ^ mask;                       // matching halfwords become 0x0000
        if ((temp - low_bits) & ~temp & 0x80008000u) break;    // non-zero if any halfword of x is 0x0000

        offset += 4;

    } while (offset < 0);

    return (count - ((uint32_t)(-offset) >> 2));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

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

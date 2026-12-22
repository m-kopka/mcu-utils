#ifndef _UTILS_MEMORY_H_
#define _UTILS_MEMORY_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

/*
 *  Memory fill, copy, compare and search functions for embedded applications
 *  Martin Kopka 2026
 *
 *  All functions accept any alignment and size unless stated otherwise. Aligned blocks are processed
 *  4 bytes at a time (2 bytes if two buffers differ in alignment by 2), the remaining bytes one at a time.
 *  The _16 and _32 variants take element counts and require pointers aligned to their element size;
 *  a misaligned pointer causes a HardFault on Cortex-M0/M0+.
 *  A size or count of 0 is valid, the pointers may then be null.
 *  No function reads or writes outside the given range.
 *  The functions have no state and can be called from any context, including interrupt handlers.
 *  They are not meant for peripheral registers: the access width is not guaranteed.
 *
 *  The standard functions (memset, memcpy, memmove, memcmp, memchr) are provided because the compiler
 *  calls some of them on its own (struct copies, initializers). They always use the CPU implementation.
 *  The memory_fill... and memory_copy... functions are weak and may be replaced by the application
 *  (e.g. with a DMA version); such a replacement never affects the standard functions.
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

//---- MEMORY FILL FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------

// standard memset: sets len bytes at dest to the low byte of val
// returns dest; always uses the CPU implementation, an application replacement of memory_fill() does not affect it
void* memset(void *dest, int val, size_t len);

// sets size bytes at destination to value
// returns a pointer past the last byte written (destination + size)
// weak: may be replaced by the application (e.g. with a DMA version), memset() is not affected
void* memory_fill(void *destination, uint8_t value, uint32_t size);

// sets count 16-bit elements at destination to value, destination must be 2-byte aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
uint16_t* memory_fill_16(uint16_t *destination, uint16_t value, uint32_t count);

// sets count 32-bit elements at destination to value, destination must be 4-byte aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
uint32_t* memory_fill_32(uint32_t *destination, uint32_t value, uint32_t count);

//---- MEMORY COPY FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------

// standard memcpy: copies count bytes from src to dest, the blocks must not overlap (use memmove() for overlapping blocks)
// returns dest; always uses the CPU implementation, an application replacement of memory_copy() does not affect it
void* memcpy(void* restrict dest, const void* restrict src, size_t count);

// standard memmove: copies count bytes from src to dest, the blocks may overlap
// if dest starts inside the source block, the copy runs backwards one byte at a time (slower), otherwise the fast forward copy is used
// returns dest
void* memmove(void* dest, const void* src, size_t count);

// copies size bytes from source to destination, the blocks must not overlap (use memmove() for overlapping blocks)
// returns a pointer past the last byte written (destination + size)
// weak: may be replaced by the application (e.g. with a DMA version), memcpy() and memmove() are not affected
void* memory_copy(void *destination, const void *source, uint32_t size);

// copies count 16-bit elements from source to destination, both pointers must be 2-byte aligned, the blocks must not overlap
// copies 4 bytes at a time if both pointers have the same 4-byte alignment, 2 bytes at a time otherwise
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
uint16_t* memory_copy_16(uint16_t* destination, const uint16_t *source, uint32_t count);

// copies count 32-bit elements from source to destination, both pointers must be 4-byte aligned, the blocks must not overlap
// skips all alignment checks, the fastest copy for blocks known to be aligned
// returns a pointer past the last element written (destination + count)
// weak: may be replaced by the application (e.g. with a DMA version)
uint32_t* memory_copy_32(uint32_t *destination, const uint32_t *source, uint32_t count);

//---- MEMORY COMPARE FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------

// standard memcmp: compares count bytes, the bytes are compared as unsigned values
// returns < 0 if the first differing byte is lower in str1, > 0 if it is higher, 0 if the blocks are equal
int memcmp(const void *str1, const void *str2, size_t count);

// returns true if the first size bytes of both blocks are equal
bool memory_compare_equal(const void *buffer_a, const void *buffer_b, uint32_t size);

// compares size bytes, the bytes are compared as unsigned values (useful for sorting and binary search)
// returns -1 if the first differing byte is lower in buffer_a, 1 if it is higher, 0 if the blocks are equal
int32_t memory_compare_search(const void *buffer_a, const void *buffer_b, uint32_t size);

// returns the index of the first byte that differs between the two blocks, or size if the blocks are equal
uint32_t memory_compare_find_difference(const void *buffer_a, const void *buffer_b, uint32_t size);

//---- MEMORY FIND FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------

// standard memchr: searches the first n bytes for the low byte of c
// returns a pointer to the first matching byte, or a null pointer if not found
void* memchr(const void *str, int c, size_t n);

// returns the index of the first byte equal to value, or size if not found
uint32_t memory_find(const void *buffer, uint8_t value, uint32_t size);

// returns the index of the first 16-bit element equal to value, or count if not found; buffer must be 2-byte aligned
uint32_t memory_find_16(const uint16_t* buffer, uint16_t value, uint32_t count);

// returns the index of the first 32-bit element equal to value, or count if not found; buffer must be 4-byte aligned
uint32_t memory_find_32(const uint32_t* buffer, uint32_t value, uint32_t count);

// returns the index of the first byte not equal to value, or size if all bytes are equal to value
// (e.g. blank check of an erased flash page: memory_find_different(page, 0xff, size) == size)
uint32_t memory_find_different(const void *buffer, uint8_t value, uint32_t size);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_MEMORY_H_ */

#ifndef _UTILS_MEMORY_H_
#define _UTILS_MEMORY_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------



//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

//---- MEMORY COMPARE FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------

int memcmp(const void *str1, const void *str2, size_t count);

bool memory_compare_equal(const void *buffer_a, const void *buffer_b, uint32_t size);

int32_t memory_compare_search(const void *buffer_a, const void *buffer_b, uint32_t size);

uint32_t memory_compare_find_difference(const void *buffer_a, const void *buffer_b, uint32_t size);

//---- MEMORY FIND FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------

void *memchr(const void *str, int c, size_t n);

uint32_t memory_find(const void *buffer, uint8_t value, uint32_t size);

uint32_t memory_find_16(const uint16_t* buffer, uint16_t value, uint32_t count);

uint32_t memory_find_32(const uint32_t* buffer, uint32_t value, uint32_t count);

uint32_t memory_find_different(const void *buffer, uint8_t value, uint32_t size);

//---- MEMORY FILL FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------

void* memset(void *dest, int val, size_t len);

void* memory_fill(void *destination, uint8_t value, uint32_t size);

uint16_t* memory_fill_16(uint16_t *destination, uint16_t value, uint32_t count);

uint32_t* memory_fill_32(uint32_t *destination, uint32_t value, uint32_t count);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_MEMORY_H_ */

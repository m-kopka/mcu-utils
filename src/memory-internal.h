#ifndef _UTILS_MEMORY_INTERNAL_H_
#define _UTILS_MEMORY_INTERNAL_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

/*
 *  Internal definitions shared by the memory module source files, not part of the API
 *  Martin Kopka 2026
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include <stdint.h>

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

typedef uint32_t __attribute__((may_alias)) __memory_word_t;        // 32-bit word that may alias any other type; used for word-wide access to byte and halfword buffers
typedef uint16_t __attribute__((may_alias)) __memory_halfword_t;    // 16-bit halfword that may alias any other type; used for halfword-wide access to byte buffers

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_MEMORY_INTERNAL_H_ */

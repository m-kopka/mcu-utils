#ifndef _UTILS_PRINTF_H_
#define _UTILS_PRINTF_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

/*  printf implementation for embedded applications
 *  Martin Kopka 2026
 *
 *  Uses the string_format API provided in string_format.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include <stdarg.h>

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// prints a formatted string to the output hook implemented by putc() and puts()
int printf(const char *format, ...);

// same as printf(), but takes the arguments as a va_list (for implementing own variadic wrappers)
int printf_va(const char *format, va_list args);

// prints a single character. Used by printf and must be defined by the application
void putc(char c);

// prints a null-terminated string. Used by printf and can be overloaded by the application's more efficient implementation
void puts(const char *str);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_PRINTF_H_ */

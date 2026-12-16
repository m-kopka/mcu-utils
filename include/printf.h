#ifndef _UTILS_PRINTF_H_
#define _UTILS_PRINTF_H_

/*  printf implementation for embedded applications
 *  Martin Kopka 2025
 *
 *  Uses the string_format API provided in string_format.h
*/

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// prints a formatted string to the output hook implemented by putc() and puts()
int printf(const char *format, ...);

// used by printf and must be defined by the application
void putc(char c);

// used by printf and must be defined by the application
void puts(const char *str);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_PRINTF_H_ */

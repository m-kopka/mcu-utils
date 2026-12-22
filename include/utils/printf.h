#ifndef _UTILS_PRINTF_H_
#define _UTILS_PRINTF_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

/*
 *  printf implementation for embedded applications
 *  Martin Kopka 2026
 *
 *  Uses the string_format API provided in string_format.h
 *
 *  Format specifier syntax:  %[flags][*][decimals][length]specifier
 *
 *  Specifiers:
 *  d, i    signed decimal integer
 *  u       unsigned decimal integer
 *  o       unsigned octal
 *  x, X    unsigned hexadecimal (lowercase, uppercase)
 *  c       character
 *  s       null-terminated string ("(null)" for a null pointer)
 *  p       pointer, 8 hex digits
 *  m       CUSTOM: integer divided by 1000 (e.g. mV printed as V), rounded half away from zero
 *  %       prints '%'
 *
 *  Flags (integers and %m only):
 *  +       always print the sign (signed conversions d, i, m only)
 *  space   print a space if no sign is printed (signed conversions d, i, m only)
 *  #       prefix 0, 0x or 0X for o, x, X (non-zero values only)
 *  0       pad with zeros instead of spaces
 *
 *  Width:
 *  *       field width is passed as an int argument
 *          CUSTOM: the width argument FOLLOWS the value argument: printf("%*d", value, width)
 *          a negative width left-justifies the field (the standard '-' flag is not supported)
 *          width applies to all specifiers except %%, it is limited to 255
 *          %c and %s are always padded with spaces
 *          numbers in the format string are NOT a width (see decimals)
 *
 *  Decimals:
 *  CUSTOM: a digit 1 to 3 in the format string sets the number of decimal places of %m (default 0, values above 3 are clamped to 3)
 *          printf("%m", 12345) prints "12", printf("%2m", 12345) prints "12.35", printf("%*2m", 12345, 8) prints "   12.35"
 *          the number is ignored by all other specifiers
 *          a '0' directly after '%' is always the zero-padding flag, not a number of decimal places
 *
 *  Length modifiers:
 *  l, h, z ignored (32-bit target, smaller types are promoted to int)
 *  ll      64-bit integers are not supported: the argument is consumed and "(ll)" is printed
 *
 *  Invalid specifiers print nothing and consume no argument.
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

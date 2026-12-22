#ifndef _UTILS_STRING_H_
#define _UTILS_STRING_H_

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

/*
 *  String handling and string/number conversion functions for embedded applications
 *  Martin Kopka 2026
 *
 *  All functions expect valid pointers to null-terminated strings, null pointers are not checked
 *  (except the result pointer of the string_convert_to_... functions and destination buffers passed with size 0).
 *  Functions writing into a buffer take its size and never write beyond it.
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include <stdint.h>
#include <stdbool.h>

//---- STRING EXAMINATION FUNCTIONS ------------------------------------------------------------------------------------------------------------------------------

// returns the number of characters in a null-terminated string, excluding the terminator
uint32_t string_get_length(const char *string);

// returns true if two strings are equal
bool string_compare_equal(const char *string_a, const char *string_b);

// compares two strings character by character, the characters are compared as unsigned values
// returns < 0 if string_a sorts before string_b, > 0 if after, 0 if the strings are equal (useful for binary search)
int string_compare_search(const char *string_a, const char *string_b);

// returns true if ref_string is found in string at the start_index position (string_compare_part_equal("abCDe", "CD", 2) returns true)
// a negative start_index aligns the end of ref_string relative to the end of string: -1 compares the last characters of string,
// -2 the characters before them, etc. (string_compare_part_equal("abcDE", "DE", -1) returns true)
// returns false if ref_string does not fit into string at the given position
bool string_compare_part_equal(const char *string, const char *ref_string, int start_index);

//---- STRING MANIPULATION FUNCTIONS -----------------------------------------------------------------------------------------------------------------------------

// copies the source string into the destination buffer, truncates the copy if it does not fit
// the destination is always null-terminated (if destination_size > 0)
// returns the length of the source string; a value >= destination_size means the copy was truncated
// if destination_size is 0, nothing is written (destination may be a null pointer), only the length of the source is returned
uint32_t string_copy(char *destination, const char *source, uint32_t destination_size);

// appends the source string to the string already in the destination buffer, truncates the result if it does not fit
// the destination is always null-terminated (if destination_size > 0); if the original destination string is not terminated
// within destination_size, it is truncated to destination_size - 1 characters
// returns the length of the complete result; a value >= destination_size means the result was truncated
// if destination_size is 0, the destination is neither read nor written (it may be a null pointer), only the length of the source is returned
uint32_t string_append(char *destination, const char *source, uint32_t destination_size);

// reverses the order of characters in a string in place
void string_reverse(char *string);

// removes all characters outside the printable ASCII range ' ' to '~' from a string in place
// (control characters including \t, \r and \n, DEL and all characters above 0x7f are removed)
// returns the new length of the string
uint32_t string_strip_nonprintable(char *string);

// converts all uppercase letters A-Z in a string to lowercase in place, other characters are left unchanged
void string_to_lowercase(char *string);

// converts all lowercase letters a-z in a string to uppercase in place, other characters are left unchanged
void string_to_uppercase(char *string);

//---- STRING TO NUMBER CONVERSION FUNCTIONS ---------------------------------------------------------------------------------------------------------------------

// converts a decimal string to a signed 32-bit integer
// accepts an optional leading '+' or '-' followed by at least one digit, no other characters (no spaces)
// returns false if the string is not a valid number or the value is out of the int32_t range
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_to_int32(int32_t *result, const char *string);

// converts a decimal string to an unsigned 32-bit integer
// accepts an optional leading '+' followed by at least one digit, no other characters (no spaces, no '-')
// returns false if the string is not a valid number or the value is out of the uint32_t range
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_to_uint32(uint32_t *result, const char *string);

// converts a hexadecimal string to an unsigned 32-bit integer
// accepts an optional "0x" or "0X" prefix followed by at least one digit 0-9, a-f or A-F, no other characters (no spaces, no sign)
// returns false if the string is not a valid number or the value does not fit into 32 bits (leading zeros are allowed)
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_hex_to_uint32(uint32_t *result, const char *string);

//---- NUMBER TO STRING CONVERSION FUNCTIONS ---------------------------------------------------------------------------------------------------------------------

// converts a signed 32-bit integer to a decimal string, negative numbers are preceded by '-'
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string including the sign; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_from_int32(char *string, int32_t number, uint32_t string_size);

// converts an unsigned 32-bit integer to a decimal string
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_from_uint32(char *string, uint32_t number, uint32_t string_size);

// converts an unsigned 32-bit integer to a lowercase hexadecimal string without a prefix and without leading zeros
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_hex_from_uint32(char *string, uint32_t number, uint32_t string_size);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_STRING_H_ */

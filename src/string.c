
/*
 *  String handling and string/number conversion functions for embedded applications
 *  Martin Kopka 2026
 *
 *  API description in utils/string.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/string.h"

//---- STRING EXAMINATION FUNCTIONS ------------------------------------------------------------------------------------------------------------------------------

// returns the number of characters in a null-terminated string, excluding the terminator
uint32_t string_get_length(const char *string) {

    uint32_t size = 0;
    while(*string++ != '\0') size++;
    return size;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// returns true if two strings are equal
bool string_compare_equal(const char *string_a, const char *string_b) {

    while (*string_a == *string_b++) {

        if (*string_a++ == '\0') return true;
    }

	return false;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// compares two strings character by character, the characters are compared as unsigned values
// returns < 0 if string_a sorts before string_b, > 0 if after, 0 if the strings are equal (useful for binary search)
int string_compare_search(const char *string_a, const char *string_b) {

    while (*string_a == *string_b++) {

        if (*string_a++ == '\0') return (0);
    }

    return (*(const unsigned char *)string_a - *(const unsigned char *)(string_b - 1));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// returns true if ref_string is found in string at the start_index position (string_compare_part_equal("abCDe", "CD", 2) returns true)
// a negative start_index aligns the end of ref_string relative to the end of string: -1 compares the last characters of string,
// -2 the characters before them, etc. (string_compare_part_equal("abcDE", "DE", -1) returns true)
// returns false if ref_string does not fit into string at the given position
bool string_compare_part_equal(const char *string, const char *ref_string, int start_index) {

    int length = (int)string_get_length(string);
    if (start_index < 0) start_index = length - string_get_length(ref_string) + (start_index + 1);
    if ((start_index >= length) || (start_index < 0)) return false;

    string += start_index;

    while (*ref_string != '\0') {

        if (*string++ != *ref_string++) return false;
    }

    return true;
}

//---- STRING MANIPULATION FUNCTIONS -----------------------------------------------------------------------------------------------------------------------------

// copies the source string into the destination buffer, truncates the copy if it does not fit
// the destination is always null-terminated (if destination_size > 0)
// returns the length of the source string; a value >= destination_size means the copy was truncated
// if destination_size is 0, nothing is written (destination may be a null pointer), only the length of the source is returned
uint32_t string_copy(char *destination, const char *source, uint32_t destination_size) {

    uint32_t count = 0;

    while (*source != '\0') {

        char c = *source++;
        if (count + 1 < destination_size) destination[count] = c;
        count++;
    }

    if (destination_size > 0) destination[(count < destination_size) ? count : destination_size - 1] = '\0';
    return count;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// appends the source string to the string already in the destination buffer, truncates the result if it does not fit
// the destination is always null-terminated (if destination_size > 0); if the original destination string is not terminated
// within destination_size, it is truncated to destination_size - 1 characters
// returns the length of the complete result; a value >= destination_size means the result was truncated
// if destination_size is 0, the destination is neither read nor written (it may be a null pointer), only the length of the source is returned
uint32_t string_append(char *destination, const char *source, uint32_t destination_size) {

    uint32_t count = 0;
    while ((count < destination_size) && (destination[count] != '\0')) count++;

    while (*source != '\0') {

        char c = *source++;
        if (count + 1 < destination_size) destination[count] = c;
        count++;
    }

    if (destination_size > 0) destination[(count < destination_size) ? count : destination_size - 1] = '\0';
    return count;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// reverses the order of characters in a string in place
void string_reverse(char *string) {

    int low_index = 0;
    int high_index = (int)string_get_length(string) - 1;

    while (low_index < high_index) {

        char temp = string[low_index];
        string[low_index++] = string[high_index];
        string[high_index--] = temp;
    }
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// removes all characters outside the printable ASCII range ' ' to '~' from a string in place
// (control characters including \t, \r and \n, DEL and all characters above 0x7f are removed)
// returns the new length of the string
uint32_t string_strip_nonprintable(char *string) {

    uint32_t count = 0;
    uint32_t shift_size = 1;

    while ((string[count] >= ' ') && (string[count] <= '~')) count++;   // traverse up to the first non-conforming character

    while (string[count] != '\0') {

        string[count] = string[count + shift_size];

        // not printable
        if ((string[count] < ' ') || (string[count] > '~')) shift_size++;
        else count++;
    }

    return count;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts all uppercase letters A-Z in a string to lowercase in place, other characters are left unchanged
void string_to_lowercase(char *string) {

    while (*string != '\0') {

        if ((*string >= 'A') && (*string <= 'Z')) *string += 'a' - 'A';
        string++;
    }
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts all lowercase letters a-z in a string to uppercase in place, other characters are left unchanged
void string_to_uppercase(char *string) {

    while (*string != '\0') {

        if ((*string >= 'a') && (*string <= 'z')) *string -= 'a' - 'A';
        string++;
    }
}

//---- STRING TO NUMBER CONVERSION FUNCTIONS ---------------------------------------------------------------------------------------------------------------------

// converts a decimal string to a signed 32-bit integer
// accepts an optional leading '+' or '-' followed by at least one digit, no other characters (no spaces)
// returns false if the string is not a valid number or the value is out of the int32_t range
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_to_int32(int32_t *result, const char *string) {

    int32_t sign = 1;
    uint32_t temp_result = 0;

    // consume both '+' and '-', note the sign
    if ((*string == '-') || (*string == '+')) {

        if (*string++ == '-') sign = -1;
    }

    if (*string == '\0') return false;  // do not consider "", "+", "-" a zero

    while (true) {

        int digit = 0;
        if ((*string >= '0') && (*string <= '9')) digit = *string++ - '0';
        else {

            if (*string != '\0') return false;
            if (result != 0) *result = (sign < 0) ? (int32_t)(0 - temp_result) : (int32_t)temp_result;
            return true;
        }

        if (temp_result > (0x80000000 - (sign == 1) - digit) / 10) return false;    // do not let the result overflow
        temp_result = temp_result * 10 + digit;
    }
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts a decimal string to an unsigned 32-bit integer
// accepts an optional leading '+' followed by at least one digit, no other characters (no spaces, no '-')
// returns false if the string is not a valid number or the value is out of the uint32_t range
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_to_uint32(uint32_t *result, const char *string) {

    if (*string == '+') string++;       // consume '+'
    if (*string == '\0') return false;  // do not consider "", "+" a zero

    uint32_t temp_result = 0;

    while (true) {

        int digit = 0;
        if ((*string >= '0') && (*string <= '9')) digit = *string++ - '0';
        else {

            if (*string != '\0') return false;
            if (result != 0) *result = temp_result;
            return true;
        }

        if (temp_result > (0xffffffff - digit) / 10) return false;  // do not let the result overflow
        temp_result = temp_result * 10 + digit;
    }
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts a hexadecimal string to an unsigned 32-bit integer
// accepts an optional "0x" or "0X" prefix followed by at least one digit 0-9, a-f or A-F, no other characters (no spaces, no sign)
// returns false if the string is not a valid number or the value does not fit into 32 bits (leading zeros are allowed)
// the result is written only if true is returned; passing a null result pointer only checks if the string is a valid number
bool string_convert_hex_to_uint32(uint32_t *result, const char *string) {

    if ((string[0] == '0') && ((string[1] == 'x') || (string[1] == 'X'))) string += 2;  // consume a leading "0x" or "0X"
    if (*string == '\0') return false;                                                  // do not consider "" a zero

    uint32_t temp_result = 0;

    while (true) {

        int digit = 0;
        if      ((*string >= '0') && (*string <= '9')) digit = *string++ - '0';
        else if ((*string >= 'a') && (*string <= 'f')) digit = 10 + *string++ - 'a';
        else if ((*string >= 'A') && (*string <= 'F')) digit = 10 + *string++ - 'A';
        else {

            if (*string != '\0') return false;
            if (result != 0) *result = temp_result;
            return true;
        }

        if (temp_result > 0x0FFFFFFF) return false;     // do not let the result overflow
        temp_result = temp_result * 16 + digit;
    }
}

//---- NUMBER TO STRING CONVERSION FUNCTIONS ---------------------------------------------------------------------------------------------------------------------

// converts a signed 32-bit integer to a decimal string, negative numbers are preceded by '-'
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string including the sign; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_from_int32(char *string, int32_t number, uint32_t string_size) {

    uint32_t count = 0;
    char temp_buffer[10];    // int32_t magnitude is 10 deximal digits long at most (2147483648)
    uint32_t magnitude = 0;
    bool is_negative = false;

    if (number < 0) {

        is_negative = true;
        magnitude = 0 - (uint32_t)number;

    } else magnitude = (uint32_t)number;

    do {
        int digit = magnitude % 10;
        magnitude = magnitude / 10;

        temp_buffer[count++] = digit + '0';

    } while (magnitude > 0);

    if (string_size == 0) return count + is_negative;    // nothing fits, only report the length

    if (is_negative && string_size > 1) {
        *string++ = '-';
        string_size--;
    }

    int copy_size = (count < string_size - 1) ? count : string_size - 1;
    char *temp_ptr = temp_buffer + count - 1;
    for (int i = 0; i < copy_size; i++) *string++ = *temp_ptr--;
    *string = '\0';

    return count + is_negative;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts an unsigned 32-bit integer to a decimal string
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_from_uint32(char *string, uint32_t number, uint32_t string_size) {

    uint32_t count = 0;
    char temp_buffer[10];    // uint32_t is 10 deximal digits long at most (4294967295)

    do {
        int digit = number % 10;
        number = number / 10;

        temp_buffer[count++] = digit + '0';

    } while (number > 0);

    if (string_size == 0) return count;    // nothing fits, only report the length

    int copy_size = (count < string_size - 1) ? count : string_size - 1;
    char *temp_ptr = temp_buffer + count - 1;
    for (int i = 0; i < copy_size; i++) *string++ = *temp_ptr--;
    *string = '\0';

    return count;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// converts an unsigned 32-bit integer to a lowercase hexadecimal string without a prefix and without leading zeros
// if the string does not fit, it is truncated (the leading characters are kept); the output is always null-terminated (if string_size > 0)
// returns the length of the complete string; a value >= string_size means the string was truncated
// if string_size is 0, nothing is written (string may be a null pointer), only the length is returned (useful to measure the required buffer size)
uint32_t string_convert_hex_from_uint32(char *string, uint32_t number, uint32_t string_size) {

    uint32_t count = 0;
    char temp_buffer[8];    // uint32_t is 8 hexadeximal digits long at most

    do {
        int digit = number & 0xf;
        number = number >> 4;

        if (digit <= 9) temp_buffer[count++] = digit + '0';
        else            temp_buffer[count++] = digit - 10 + 'a';

    } while (number > 0);

    if (string_size == 0) return count;    // nothing fits, only report the length

    int copy_size = (count < string_size - 1) ? count : string_size - 1;
    char *temp_ptr = temp_buffer + count - 1;
    for (int i = 0; i < copy_size; i++) *string++ = *temp_ptr--;
    *string = '\0';

    return count;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------


/*
 *  String formatting API for embedded applications
 *  Martin Kopka 2026
 *
 *  API description in utils/string_format.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/string_format.h"

//---- CONSTANTS -------------------------------------------------------------------------------------------------------------------------------------------------

#define STRING_FORMAT_MAX_WIDTH             255     // field width limit, protects against garbage width arguments printing millions of spaces
#define STRING_FORMAT_MILLI_DECIMALS        0       // default number of decimal places of %m
#define STRING_FORMAT_MILLI_MAX_DECIMALS    3       // maximum number of decimal places of %m

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

typedef enum {

    STATE_DEFAULT,      // waiting for %, else printing characters
    STATE_FLAGS,        // reading flags
    STATE_WIDTH,        // reading width
    STATE_DECIMALS,     // reading number of decimal places (used by %m only)
    STATE_LENGTH,       // reading length modifiers (l, h, z)
    STATE_SPECIFIER     // parsing specifier (arg data type)

} format_state_t;

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

typedef enum {

    FORMAT_INT_FLAG_SIGNED                  = (1 << 0),
    FORMAT_INT_FLAG_FORCE_PLUS_SIGN         = (1 << 1),
    FORMAT_INT_FLAG_INSERT_SPACE            = (1 << 2),
    FORMAT_INT_FLAG_PRINT_FORMAT_SPECIFIER  = (1 << 3),
    FORMAT_INT_FLAG_PAD_WITH_ZEROS          = (1 << 4),
    FORMAT_INT_FLAG_LEFT_JUSTIFY            = (1 << 5),
    FORMAT_INT_FLAG_UPPERCASE               = (1 << 6)

} format_integer_flag_t;

//---- STRUCTS ---------------------------------------------------------------------------------------------------------------------------------------------------

// context maintained while formatting a string into a buffer
typedef struct {

    char *buffer;       // destination buffer
    uint32_t size;      // buffer size including space for the null terminator
    uint32_t position;  // number of characters produced so far

} __buffer_sink_t;

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink storing characters into a buffer, characters exceeding the buffer are counted but discarded
static void __sink_buffer(char c, void *context);

// converts an integer to text in the selected base and passes it to the sink; applies sign, prefix, padding and justification flags
// returns the number of characters produced
static int __format_integer(string_format_sink_t sink, void *context, uint32_t num, uint8_t base, uint32_t flags, int width);

// divides a number by 1000, rounds it to the selected number of decimal places and passes it to the sink; applies sign, padding and justification flags
// returns the number of characters produced
static int __format_milli(string_format_sink_t sink, void *context, int32_t value, uint32_t flags, int width, int decimals);

// passes a field to the sink: padding, sign, prefix and body; applies padding and justification flags
// returns the number of characters produced
static int __format_field(string_format_sink_t sink, void *context, char sign, const char *prefix, const char *body, int body_length, uint32_t flags, int width);

// passes a character to the sink repeatedly, returns the number of characters produced
static int __format_repeat(string_format_sink_t sink, void *context, char c, int count);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// formats a string into a buffer, never writes more than size bytes, the result is always null-terminated (if size > 0)
// returns the length the full string would have; a value >= size means the output was truncated
int string_format_to_buffer(char *buffer, uint32_t size, const char *format, ...) {

    va_list args;
    va_start(args, format);
    int count = string_format_to_buffer_va(buffer, size, format, args);
    va_end(args);

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// same as string_format_to_buffer(), but takes the arguments as a va_list (for implementing own variadic wrappers)
int string_format_to_buffer_va(char *buffer, uint32_t size, const char *format, va_list args) {

    __buffer_sink_t sink = {.buffer = buffer, .size = size, .position = 0};

    string_format_to_sink(__sink_buffer, &sink, format, args);

    // terminate the string, at the end of the text or at the last byte of the buffer if truncated
    if (size > 0) buffer[(sink.position < size) ? sink.position : size - 1] = '\0';

    return (sink.position);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// formats the string and passes every resulting character to the sink
// returns the total number of characters produced (also those the sink could not store)
int string_format_to_sink(string_format_sink_t sink, void *context, const char *format, va_list args) {

    format_state_t state = STATE_DEFAULT;
    int width = 0;
    bool width_from_args = false;           // '*' found, the width is passed as an additional argument
    int decimals = -1;                      // number of decimal places from the format string, -1 if not specified
    int long_count = 0;                     // number of 'l' length modifiers
    format_integer_flag_t int_flags = 0;
    int count = 0;                          // number of characters passed to the sink

    while (*format != '\0') {

        switch (state) {

            case STATE_DEFAULT: {

                switch (*format) {

                    // format specifier start, start parsing it
                    case '%': state = STATE_FLAGS; break;

                    // normal character
                    default: sink(*format, context); count++; break;
                }

            } break;

            case STATE_FLAGS: {

                switch (*format) {

                    // forces to preceed the result with a plus or minus sign (+ or -) even for positive numbers. By default, only negative numbers are preceded with a - sign.
                    case '+': int_flags |= FORMAT_INT_FLAG_FORCE_PLUS_SIGN; break;

                    // if no sign is going to be written, a blank space is inserted before the value.
                    case ' ': int_flags |= FORMAT_INT_FLAG_INSERT_SPACE; break;

                    // used with o, x or X specifiers the value is preceeded with 0, 0x or 0X respectively for values different than zero.
                    case '#': int_flags |= FORMAT_INT_FLAG_PRINT_FORMAT_SPECIFIER; break;

                    // left-pads the number with zeroes (0) instead of spaces when padding is specified (see width sub-specifier).
                    case '0': int_flags |= FORMAT_INT_FLAG_PAD_WITH_ZEROS; break;

                    // no valid flag specified, don't consume the format character
                    default: {

                        format--;
                        state = STATE_WIDTH;

                    } break;
                }

            } break;

            case STATE_WIDTH: {

                switch (*format) {

                    // the width is not specified in the format string, but as an additional integer argument
                    // CUSTOM: unlike in standard printf, the width argument FOLLOWS the argument that has to be formatted
                    // a negative width left-justifies the field (replaces the standard '-' flag)
                    case '*': width_from_args = true; break;

                    // width not specified, don't consume the format character
                    default: format--; break;
                }

                state = STATE_DECIMALS;

            } break;

            case STATE_DECIMALS: {

                // CUSTOM: a number in the format string sets the decimal places of %m and is ignored by all other specifiers
                if ((*format >= '0') && (*format <= '9')) {

                    if (decimals < 0) decimals = 0;
                    if (decimals < 100) decimals = decimals * 10 + (*format - '0');    // limit to avoid overflow, clamped later

                // no decimal places specified, don't consume the format character
                } else {

                    format--;
                    state = STATE_LENGTH;
                }

            } break;

            case STATE_LENGTH: {

                switch (*format) {

                    // 'l' and 'h' (and 'z') are ignored: on this target long and size_t are 32 bit and char/short are promoted to int
                    // 'll' (64-bit) is not supported, but counted so that the 64-bit argument is still consumed (see STATE_SPECIFIER)
                    case 'l': long_count++; break;
                    case 'h':
                    case 'z': break;

                    // no length modifier, don't consume the format character
                    default: {

                        format--;
                        state = STATE_SPECIFIER;

                    } break;
                }

            } break;

            // parse the specifier (argument data type)
            case STATE_SPECIFIER: {

                char specifier = *format;
                uint32_t value = 0;             // integer, character or pointer argument
                const char *string = 0;         // string argument
                bool has_argument = true;       // false for specifiers, which do not consume an argument
                bool is_64bit = false;          // 'll' integer argument, consumed but not printed

                // read the value argument; the type passed to va_arg must match the type the caller passed (char and short are promoted to int)
                switch (specifier) {

                    case 'd':
                    case 'i':
                    case 'u':
                    case 'o':
                    case 'x':
                    case 'X': {

                        if (long_count >= 2) {

                            (void)va_arg(args, unsigned long long);
                            is_64bit = true;

                        } else if ((specifier == 'd') || (specifier == 'i')) value = (uint32_t)va_arg(args, int);
                        else value = va_arg(args, unsigned int);

                    } break;

                    case 'm':
                    case 'c': value = (uint32_t)va_arg(args, int); break;

                    case 's': string = va_arg(args, const char*); break;

                    case 'p': value = (uint32_t)(uintptr_t)va_arg(args, void*); break;

                    // '%' and invalid specifiers consume no argument
                    default: has_argument = false; break;
                }

                // the width argument follows the value argument
                if (width_from_args && has_argument) width = va_arg(args, int);

                // negative width means left justification
                if (width < 0) {

                    int_flags |= FORMAT_INT_FLAG_LEFT_JUSTIFY;
                    width = (width < -STRING_FORMAT_MAX_WIDTH) ? STRING_FORMAT_MAX_WIDTH : -width;

                } else if (width > STRING_FORMAT_MAX_WIDTH) width = STRING_FORMAT_MAX_WIDTH;

                // 64-bit integers are not supported, print a visible marker instead of a wrong number
                if (is_64bit) specifier = 'L';

                switch (specifier) {

                    // Signed decimal integer
                    case 'd':
                    case 'i': count += __format_integer(sink, context, value, 10, int_flags | FORMAT_INT_FLAG_SIGNED, width); break;

                    // unsigned decimal integer
                    case 'u': count += __format_integer(sink, context, value, 10, int_flags, width); break;

                    // unsigned octal
                    case 'o': count += __format_integer(sink, context, value, 8, int_flags, width); break;

                    // unsigned hexadecimal integer
                    case 'x': count += __format_integer(sink, context, value, 16, int_flags, width); break;

                    // unsigned hexadecimal integer (uppercase)
                    case 'X': count += __format_integer(sink, context, value, 16, int_flags | FORMAT_INT_FLAG_UPPERCASE, width); break;

                    // TODO: float

                    // character, padded with spaces to the width
                    case 'c': {

                        char c = (char)value;
                        count += __format_field(sink, context, 0, "", &c, 1, int_flags & FORMAT_INT_FLAG_LEFT_JUSTIFY, width);

                    } break;

                    // string of characters, padded with spaces to the width
                    case 's': {

                        if (string == 0) string = "(null)";

                        int length = 0;
                        while (string[length] != '\0') length++;

                        count += __format_field(sink, context, 0, "", string, length, int_flags & FORMAT_INT_FLAG_LEFT_JUSTIFY, width);

                    } break;

                    // pointer address
                    case 'p': count += __format_integer(sink, context, value, 16, int_flags | FORMAT_INT_FLAG_PAD_WITH_ZEROS | FORMAT_INT_FLAG_UPPERCASE, 8); break;

                    // a % followed by another % character will write a single % to the stream.
                    case '%': sink('%', context); count++; break;

                    // CUSTOM: divide a number by 1000 and print it rounded to the selected number of decimal places (default 0)
                    case 'm': count += __format_milli(sink, context, (int32_t)value, int_flags | FORMAT_INT_FLAG_SIGNED, width, (decimals < 0) ? STRING_FORMAT_MILLI_DECIMALS : decimals); break;

                    // unsupported 64-bit integer, the argument was consumed
                    case 'L': count += __format_field(sink, context, 0, "", "(ll)", 4, int_flags & FORMAT_INT_FLAG_LEFT_JUSTIFY, width); break;

                    // invalid specifier, nothing printed
                    default: break;
                }

                state = STATE_DEFAULT;
                width = 0;
                width_from_args = false;
                decimals = -1;
                long_count = 0;
                int_flags = 0;

            } break;

            default: break;
        }

        format++;
    }

    return (count);
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// converts an integer to text in the selected base and passes it to the sink; applies sign, prefix, padding and justification flags
// returns the number of characters produced
static int __format_integer(string_format_sink_t sink, void *context, uint32_t num, uint8_t base, uint32_t flags, int width) {

    char digits[32];        // digits are written from the end of the buffer (32 is enough for any 32bit value in base 8 or higher)
    int index = sizeof(digits);
    char sign = 0;          // sign character, 0 if no sign is printed
    const char *prefix = "";

    // the sign flags apply to signed conversions only
    if (flags & FORMAT_INT_FLAG_SIGNED) {

        // number is negative (MSB set)
        if (num & 0x80000000) {

            num = -num;         // converts to unsigned with the loss of the sign
            sign = '-';         // store the sign

        } else if (flags & FORMAT_INT_FLAG_FORCE_PLUS_SIGN) sign = '+';
        else if (flags & FORMAT_INT_FLAG_INSERT_SPACE) sign = ' ';
    }

    // the prefix is printed for non-zero values only
    if ((flags & FORMAT_INT_FLAG_PRINT_FORMAT_SPECIFIER) && (num != 0)) {

        if (base == 8) prefix = "0";
        else if (base == 16) prefix = (flags & FORMAT_INT_FLAG_UPPERCASE) ? "0X" : "0x";
    }

    // convert the number to digits, least significant first
    do {

        uint32_t digit = num % base;
        num /= base;

        if (digit < 0xA) digits[--index] = '0' + digit;
        else if (flags & FORMAT_INT_FLAG_UPPERCASE) digits[--index] = 'A' + digit - 0xA;
        else digits[--index] = 'a' + digit - 0xA;

    } while ((num != 0) && (index > 0));

    return (__format_field(sink, context, sign, prefix, &digits[index], sizeof(digits) - index, flags, width));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// divides a number by 1000, rounds it to the selected number of decimal places and passes it to the sink; applies sign, padding and justification flags
// returns the number of characters produced
static int __format_milli(string_format_sink_t sink, void *context, int32_t value, uint32_t flags, int width, int decimals) {

    static const uint32_t powers_of_10[] = {1, 10, 100, 1000};

    char digits[16];        // characters are written from the end of the buffer; longest result is 7 integer digits + '.' + 3 decimals
    int index = sizeof(digits);
    char sign = 0;          // sign character, 0 if no sign is printed

    if (decimals > STRING_FORMAT_MILLI_MAX_DECIMALS) decimals = STRING_FORMAT_MILLI_MAX_DECIMALS;

    // work with the magnitude, the sign is printed separately (0u - x also works for INT32_MIN)
    uint32_t magnitude = (value < 0) ? (0u - (uint32_t)value) : (uint32_t)value;

    // round half away from zero to the selected number of decimal places
    uint32_t divisor = powers_of_10[STRING_FORMAT_MILLI_MAX_DECIMALS - decimals];
    uint32_t rounded = (magnitude + divisor / 2) / divisor;

    uint32_t integer_part = rounded / powers_of_10[decimals];
    uint32_t fraction = rounded % powers_of_10[decimals];

    // a value rounded to zero is printed without the minus sign
    if ((value < 0) && (rounded != 0)) sign = '-';
    else if (flags & FORMAT_INT_FLAG_FORCE_PLUS_SIGN) sign = '+';
    else if (flags & FORMAT_INT_FLAG_INSERT_SPACE) sign = ' ';

    // decimal places, least significant first, including leading zeros of the fraction
    for (int i = 0; i < decimals; i++) {

        digits[--index] = '0' + (fraction % 10);
        fraction /= 10;
    }

    if (decimals > 0) digits[--index] = '.';

    // integer part, at least one digit
    do {

        digits[--index] = '0' + (integer_part % 10);
        integer_part /= 10;

    } while (integer_part != 0);

    return (__format_field(sink, context, sign, "", &digits[index], sizeof(digits) - index, flags, width));
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// passes a field to the sink: padding, sign, prefix and body; applies padding and justification flags
// returns the number of characters produced
static int __format_field(string_format_sink_t sink, void *context, char sign, const char *prefix, const char *body, int body_length, uint32_t flags, int width) {

    int count = 0;

    int prefix_length = 0;
    while (prefix[prefix_length] != '\0') prefix_length++;

    // compute the padding needed to reach the field width; no padding if the field is already wider
    int length = body_length + prefix_length + (sign ? 1 : 0);
    int padding = (width > length) ? (width - length) : 0;

    // right-justified with spaces: padding goes before the sign
    if (!(flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) && !(flags & FORMAT_INT_FLAG_PAD_WITH_ZEROS)) count += __format_repeat(sink, context, ' ', padding);

    if (sign) {sink(sign, context); count++;}
    for (int i = 0; i < prefix_length; i++) {sink(prefix[i], context); count++;}

    // right-justified with zeros: padding goes between the sign/prefix and the digits
    if (!(flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) && (flags & FORMAT_INT_FLAG_PAD_WITH_ZEROS)) count += __format_repeat(sink, context, '0', padding);

    for (int i = 0; i < body_length; i++) {sink(body[i], context); count++;}

    // left-justified: padding goes after the field
    if (flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) count += __format_repeat(sink, context, ' ', padding);

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// passes a character to the sink repeatedly, returns the number of characters produced
static int __format_repeat(string_format_sink_t sink, void *context, char c, int count) {

    for (int i = 0; i < count; i++) sink(c, context);
    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// sink storing characters into a buffer, characters exceeding the buffer are counted but discarded
static void __sink_buffer(char c, void *context) {

    __buffer_sink_t *sink = context;

    if (sink->position + 1 < sink->size) sink->buffer[sink->position] = c;    // keep one byte for the terminator
    sink->position++;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------


//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "string_format.h"

//---- CONSTANTS -------------------------------------------------------------------------------------------------------------------------------------------------

typedef enum {

    STATE_DEFAULT,      // waiting for %, else printing characters
    STATE_FLAGS,        // reading flags
    STATE_WIDTH,        // reading width
    STATE_SPECIFIER     // parsing specifier (arg data type)

} format_state_t;

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

typedef enum {

    FORMAT_INT_FLAG_SIGNED = (1 << 0),
    FORMAT_INT_FLAG_FORCE_PLUS_SIGN = (1 << 1),
    FORMAT_INT_FLAG_INSERT_SPACE = (1 << 2),
    FORMAT_INT_FLAG_PRINT_FORMAT_SPECIFIER = (1 << 3),
    FORMAT_INT_FLAG_PAD_WITH_ZEROS = (1 << 4),
    FORMAT_INT_FLAG_LEFT_JUSTIFY = (1 << 5),
    FORMAT_INT_FLAG_UPPERCASE = (1 << 6)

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
static int __format_integer(string_format_sink_t sink, void *context, uint32_t num, uint8_t base, uint32_t flags, uint8_t width);

// divides a number by 1000 and passes it to the sink with selected number of decimal places, with proper rounding
// returns the number of characters produced
static int __format_int_milli(string_format_sink_t sink, void *context, int value, uint8_t dec_places);

// passes a character to the sink repeatedly, returns the number of characters produced
static int __format_repeat(string_format_sink_t sink, void *context, char c, int count);

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink storing characters into a buffer, characters exceeding the buffer are counted but discarded
static void __sink_buffer(char c, void *context) {

    __buffer_sink_t *sink = context;

    if (sink->position + 1 < sink->size) sink->buffer[sink->position] = c;    // keep one byte for the terminator
    sink->position++;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// formats a string into a buffer, never writes more than size bytes, the result is always null-terminated (if size > 0)
// returns the length the full string would have; a value >= size means the output was truncated
int format_string_to_buffer(char *buffer, uint32_t size, const char *format, ...) {

    __buffer_sink_t sink = {.buffer = buffer, .size = size, .position = 0};

    va_list args;
    va_start(args, format);
    string_format_to_sink(__sink_buffer, &sink, format, args);
    va_end(args);

    // terminate the string, at the end of the text or at the last byte of the buffer if truncated
    if (size > 0) buffer[(sink.position < size) ? sink.position : size - 1] = '\0';

    return (sink.position);
}

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// formats the string and passes every resulting character to the sink
// returns the total number of characters produced (also those the sink could not store)
int string_format_to_sink(string_format_sink_t sink, void *context, const char *format, va_list args) {

    format_state_t state = STATE_DEFAULT;
    uint8_t width = 0;
    bool width_from_args = false;           // '*' found, the width is passed as an additional argument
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

                    // left-justify within the given field width; Right justification is the default (see width sub-specifier).
                    case '-': int_flags |= FORMAT_INT_FLAG_LEFT_JUSTIFY; break;

                    // forces to preceed the result with a plus or minus sign (+ or -) even for positive numbers. By default, only negative numbers are preceded with a - sign.
                    case '+': int_flags |= FORMAT_INT_FLAG_FORCE_PLUS_SIGN; break;

                    // if no sign is going to be written, a blank space is inserted before the value.
                    case ' ': int_flags |= FORMAT_INT_FLAG_INSERT_SPACE; break;

                    // used with o, x or X specifiers the value is preceeded with 0, 0x or 0X respectively for values different than zero.
                    // used with a, A, e, E, f, F, g or G it forces the written output to contain a decimal point even if no more digits follow. By default, if no digits follow, no decimal point is written.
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

                    // width in the specifier is not supported

                    // the width is not specified in the format string, but as an additional integer argument
                    // CUSTOM: unlike in standard printf, the width argument FOLLOWS the argument that has to be formatted
                    case '*': width_from_args = true; break;

                    // width not specified, don't consume the format character
                    default: format--; break;
                }

                state = STATE_SPECIFIER;

            } break;

            // parse the specifier (argument data type)
            case STATE_SPECIFIER: {

                char specifier = *format;
                uint32_t value = 0;             // integer, character or pointer argument
                const char *string = 0;         // string argument
                bool has_argument = true;       // false for specifiers, which do not consume an argument

                // read the value argument; the type passed to va_arg must match the type the caller passed (char and short are promoted to int)
                switch (specifier) {

                    case 'd':
                    case 'i':
                    case 'm': value = (uint32_t)va_arg(args, int); break;

                    case 'u':
                    case 'o':
                    case 'x':
                    case 'X': value = va_arg(args, unsigned int); break;

                    case 'c': value = (uint32_t)va_arg(args, int); break;

                    case 's': string = va_arg(args, const char*); break;

                    case 'p': value = (uint32_t)(uintptr_t)va_arg(args, void*); break;

                    // '%' and invalid specifiers consume no argument
                    default: has_argument = false; break;
                }

                // the width argument follows the value argument
                if (width_from_args && has_argument) width = (uint8_t)va_arg(args, int);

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

                    // character
                    case 'c': sink((char)value, context); count++; break;

                    // string of characters
                    case 's': {

                        if (string == 0) string = "(null)";
                        while (*string != '\0') {sink(*string++, context); count++;}

                    } break;

                    // pointer address
                    case 'p': count += __format_integer(sink, context, value, 16, int_flags | FORMAT_INT_FLAG_PAD_WITH_ZEROS | FORMAT_INT_FLAG_UPPERCASE, 8); break;

                    // a % followed by another % character will write a single % to the stream.
                    case '%': sink('%', context); count++; break;

                    // CUSTOM: divide a number by 1000 and print it with the remainder after the decimal point
                    case 'm': count += __format_int_milli(sink, context, (int)value, width); break;

                    // invalid specifier, nothing printed
                    default: break;
                }

                state = STATE_DEFAULT;
                width = 0;
                width_from_args = false;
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
static int __format_integer(string_format_sink_t sink, void *context, uint32_t num, uint8_t base, uint32_t flags, uint8_t width) {

    char digits[32];        // digits in reverse order (32 is enough for any 32bit value in base 8 or higher)
    int digit_count = 0;
    char sign = 0;          // sign character, 0 if no sign is printed
    const char *prefix = "";
    int count = 0;

    // is in signed mode and number is negative (MSB set)
    if ((flags & FORMAT_INT_FLAG_SIGNED) && (num & 0x80000000)) {

        num = -num;         // converts to unsigned with the loss of the sign
        sign = '-';         // store the sign

    } else if (flags & FORMAT_INT_FLAG_FORCE_PLUS_SIGN) sign = '+';
    else if (flags & FORMAT_INT_FLAG_INSERT_SPACE) sign = ' ';

    if (flags & FORMAT_INT_FLAG_PRINT_FORMAT_SPECIFIER) {

        if (base == 8) prefix = "0";
        else if (base == 16) prefix = "0x";
    }

    // convert the number to digits, least significant first
    do {

        uint32_t digit = num % base;
        num /= base;

        if (digit < 0xA) digits[digit_count++] = '0' + digit;
        else if (flags & FORMAT_INT_FLAG_UPPERCASE) digits[digit_count++] = 'A' + digit - 0xA;
        else digits[digit_count++] = 'a' + digit - 0xA;

    } while ((num != 0) && (digit_count < (int)sizeof(digits)));

    // compute the padding needed to reach the field width; no padding if the number is already wider
    int prefix_length = 0;
    while (prefix[prefix_length] != '\0') prefix_length++;

    int length = digit_count + prefix_length + (sign ? 1 : 0);
    int padding = (width > length) ? (width - length) : 0;

    // right-justified with spaces: padding goes before the sign
    if (!(flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) && !(flags & FORMAT_INT_FLAG_PAD_WITH_ZEROS)) count += __format_repeat(sink, context, ' ', padding);

    if (sign) {sink(sign, context); count++;}
    for (int i = 0; i < prefix_length; i++) {sink(prefix[i], context); count++;}

    // right-justified with zeros: padding goes between the sign/prefix and the digits
    if (!(flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) && (flags & FORMAT_INT_FLAG_PAD_WITH_ZEROS)) count += __format_repeat(sink, context, '0', padding);

    while (digit_count > 0) {sink(digits[--digit_count], context); count++;}       // print the digits in reverse

    // left-justified: padding goes after the number
    if (flags & FORMAT_INT_FLAG_LEFT_JUSTIFY) count += __format_repeat(sink, context, ' ', padding);

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// divides a number by 1000 and passes it to the sink with selected number of decimal places, with proper rounding
// returns the number of characters produced
static int __format_int_milli(string_format_sink_t sink, void *context, int value, uint8_t dec_places) {

    char string[16];        // stores the string generated from the input integer
    int buff_index = 0;     // write head to the string array
    int remainder = value;
    int i = 0;
    int count = 0;

    while (remainder > 0 || i < 3) {    // iterate while there are digits left or the decimal part isn't complete

        int digit = remainder % 10;     // get last digit
        remainder /= 10;                // remove last digit

        // convert the current digit to a character and append it to the buffer; skip if the digit is ignored (dec_places setting)
        if (++i > 3 - dec_places) string[buff_index++] = digit + '0';

        // if this is the last skipped digit and is >= 5, increase the first printed digit by one (round up)
        else if ((i == 3 - dec_places) && (digit >= 5)) remainder++;

        // append a decimal point after the decimal part is finished
        if ((i == 3) && (dec_places > 0)) string[buff_index++] = '.';
    }

    if (value < 1000) string[buff_index++] = '0';        // if the value doesn't have an integer part, append a zero

    // print the buffer (the characters are in reverse order)
    while (buff_index > 0) {sink(string[--buff_index], context); count++;}

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// passes a character to the sink repeatedly, returns the number of characters produced
static int __format_repeat(string_format_sink_t sink, void *context, char c, int count) {

    for (int i = 0; i < count; i++) sink(c, context);
    return (count);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

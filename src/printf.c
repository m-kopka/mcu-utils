
/*
 *  printf implementation for embedded applications
 *  Martin Kopka 2026
 *
 *  API description in utils/printf.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "utils/printf.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

#include "utils/string_format.h"

//---- CONSTANTS -------------------------------------------------------------------------------------------------------------------------------------------------

#define PRINTF_CHAR_BUFFER_SIZE 64      // size of a temporary buffer for storing characters from printf() and sending them at once

//---- STRUCTS ---------------------------------------------------------------------------------------------------------------------------------------------------

// context maintained while formatting a string into a buffer
typedef struct {

    char *buffer;       // temporary character buffer
    uint32_t position;  // number of characters in the buffer so far

} __printf_sink_context_t;

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink forwarding characters to the puts() output hook, buffers the characters and sends them in batches via __flush_buffer()
static void __sink_printf(char c, void *context);

// sends a buffered batch of characters via puts()
static void __flush_buffer(__printf_sink_context_t *sink);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// prints a formatted string to the output hook implemented by putc() and puts()
int printf(const char *format, ...) {

    va_list args;
    va_start(args, format);
    int count = printf_va(format, args);
    va_end(args);

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// same as printf(), but takes the arguments as a va_list (for implementing own variadic wrappers)
int printf_va(const char *format, va_list args) {

    // prepare context for buffering characters
    char char_buffer[PRINTF_CHAR_BUFFER_SIZE + 1];
    __printf_sink_context_t context = {.buffer = char_buffer, .position = 0};

    int count = string_format_to_sink(__sink_printf, &context, format, args);    // call string_format_to_sink and provide our own sink, which dumps the characters to puts()

    if (context.position > 0) __flush_buffer(&context); // send the remaining characters

    return (count);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// weak implementation prints all characters using putc()
// putc() must be defined by the application
// puts() can be overloaded with a more efficient implementation
void __attribute__((weak)) puts(const char *str) {

    while (*str != '\0') putc(*(str++));
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink forwarding characters to the puts() output hook, buffers the characters and sends them in batches via __flush_buffer()
static void __sink_printf(char c, void *context) {

    __printf_sink_context_t *sink = context;

    if (c == 0) return;     // skip a null character

    // append the character to the buffer, if full send the batch
    sink->buffer[sink->position++] = c;
    if (sink->position == PRINTF_CHAR_BUFFER_SIZE) __flush_buffer(sink);
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// sends a buffered batch of characters via puts()
static void __flush_buffer(__printf_sink_context_t *sink) {

    sink->buffer[sink->position] = '\0';
    sink->position = 0;
    puts(sink->buffer);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

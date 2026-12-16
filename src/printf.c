
/*  printf implementation for embedded applications
 *  Martin Kopka 2025
 *
 *  Uses the string_format API provided in string_format.h
*/

//---- HEADERS ---------------------------------------------------------------------------------------------------------------------------------------------------

#include "printf.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

#include "string_format.h"

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink forwarding characters to the putc() and puts() output hooks
static void __sink_printf(char c, void *context);

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// prints a formatted string to the output hook implemented by putc() and puts()
int printf(const char *format, ...) {

    va_list args;
    va_start(args, format);
    int count = string_format_to_sink(__sink_printf, 0, format, args);    // call string_format_to_sing and provide our own sink, which dumps the characters to putc()
    va_end(args);

    return (count);
}

//---- INTERNAL FUNCTIONS ----------------------------------------------------------------------------------------------------------------------------------------

// sink forwarding characters to the putc() output hook
static void __sink_printf(char c, void *context) {

    (void)context;      // not needed, putc has its own state
    putc(c);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

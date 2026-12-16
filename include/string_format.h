#ifndef _UTILS_STRING_FORMAT_H_
#define _UTILS_STRING_FORMAT_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

//---- FUNCTIONS -------------------------------------------------------------------------------------------------------------------------------------------------

// receives a formatted character; context is passed through unchanged from the caller
typedef void (*string_format_sink_t)(char c, void *context);

// formats the string and passes every resulting character to the sink
// returns the total number of characters produced (also those the sink could not store)
int string_format_to_sink(string_format_sink_t sink, void *context, const char *format, va_list args);

//----------------------------------------------------------------------------------------------------------------------------------------------------------------

#endif /* _UTILS_STRING_FORMAT_H_ */

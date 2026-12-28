#ifndef MM_STRING_H
#define MM_STRING_H

#include <base/stdint.h>

/**
 * @brief Duplicate a string
 *
 * The ownership is transferred to the caller.
 * When the string is not used anymore, kstrfree() should be called.
 *
 * @param str The string to duplicate
 * @return The pointer to the cloned string, or an encoded negative kernel error
 *         code on failure
 */
char *kstrdup(const char *str);

/**
 * @brief Release the memory allocated by kstrdup()
 *
 * @param str The pointer to the duplicated string
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t kstrfree(const char *str);

#endif
#ifndef OS_LIB_H
#define OS_LIB_H

#include "types.h"

size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
void *memset(void *dst, int value, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
char *skip_spaces(char *s);
char *next_token(char **cursor);
void u32_to_dec(u32 value, char *out);
void u32_to_hex(u32 value, char *out);

#endif

#ifndef DGS_UTF8_H
#define DGS_UTF8_H

#include <stdint.h>

/* Decodes one UTF-8 code point, advancing *ptr. Invalid bytes return '?'. */
uint32_t dgs_utf8_next(const char **ptr);

#endif

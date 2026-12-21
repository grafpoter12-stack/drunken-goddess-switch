#ifndef DGS_FONT_8X8_H
#define DGS_FONT_8X8_H

#include <stdint.h>

/* Returns pointer to 8 rows (1 byte per row, MSB = left pixel) for UTF-32 code point. */
const uint8_t *dgs_font_glyph(uint32_t codepoint);

#endif

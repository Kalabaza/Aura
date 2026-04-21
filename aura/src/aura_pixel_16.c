/*******************************************************************************
 * Size: 16 px
 * Bpp: 1
 * Opts: --format lvgl --lv-include lvgl.h --no-kerning --font .pio/Jersey10-grid.ttf -r 0x20-0x7E,0xC0-0xFF --symbols °¿ÄÅÇÊÖßàáäåçèéíóöúûüğİıŞş --no-compress --lv-fallback aura_symbols --size 16 --bpp 1 -o aura/src/aura_pixel_16.c
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef AURA_PIXEL_16
#define AURA_PIXEL_16 1
#endif

#if AURA_PIXEL_16

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xff, 0xfc, 0xf0,

    /* U+0022 "\"" */
    0xde, 0xf6,

    /* U+0023 "#" */
    0xc, 0xc1, 0x98, 0xff, 0x8c, 0xc1, 0x98, 0x66,
    0xc, 0xc7, 0xfc, 0x66, 0xc, 0xc0,

    /* U+0024 "$" */
    0x10, 0xfb, 0xfe, 0xbd, 0x1f, 0x9f, 0x8b, 0xd7,
    0xfd, 0xf0, 0x80,

    /* U+0025 "%" */
    0x20, 0x4e, 0x1b, 0x66, 0x39, 0x82, 0x60, 0x19,
    0x6, 0x71, 0x9b, 0x61, 0xc8, 0x10,

    /* U+0026 "&" */
    0x78, 0x3f, 0xc, 0xc3, 0x30, 0x78, 0x3f, 0x6c,
    0xfb, 0x1c, 0xff, 0x9f, 0x70,

    /* U+0027 "'" */
    0xfc,

    /* U+0028 "(" */
    0x36, 0xcc, 0xcc, 0xcc, 0xcc, 0x63,

    /* U+0029 ")" */
    0xc6, 0x33, 0x33, 0x33, 0x33, 0x6c,

    /* U+002A "*" */
    0x25, 0x48, 0xa0,

    /* U+002B "+" */
    0x30, 0xcf, 0xff, 0x30, 0xc0,

    /* U+002C "," */
    0xf6,

    /* U+002D "-" */
    0xff, 0xf0,

    /* U+002E "." */
    0xf0,

    /* U+002F "/" */
    0x18, 0xc6, 0x63, 0x19, 0x8c, 0x66, 0x31, 0x80,

    /* U+0030 "0" */
    0x7b, 0xfc, 0xf3, 0xcf, 0x3c, 0xf3, 0xfd, 0xe0,

    /* U+0031 "1" */
    0xfd, 0xb6, 0xdb, 0x6c,

    /* U+0032 "2" */
    0x7d, 0xff, 0x18, 0x71, 0xc7, 0x1c, 0x70, 0xff,
    0xfc,

    /* U+0033 "3" */
    0x7d, 0xff, 0x18, 0x33, 0xc7, 0x81, 0xe3, 0xfe,
    0xf8,

    /* U+0034 "4" */
    0xc, 0x73, 0xdb, 0xcf, 0x3f, 0xff, 0xc, 0x30,

    /* U+0035 "5" */
    0xff, 0xfc, 0x30, 0xf9, 0xf0, 0xf3, 0xfd, 0xe0,

    /* U+0036 "6" */
    0x7d, 0xff, 0x1e, 0xf, 0xdf, 0xf1, 0xe3, 0xfe,
    0xf8,

    /* U+0037 "7" */
    0xff, 0xf0, 0xc3, 0x1c, 0xe3, 0x8c, 0x30, 0xc0,

    /* U+0038 "8" */
    0x7d, 0xff, 0x1e, 0x37, 0xdf, 0xf1, 0xe3, 0xfe,
    0xf8,

    /* U+0039 "9" */
    0x7d, 0xff, 0x1e, 0x3f, 0xef, 0xc1, 0xe3, 0xfe,
    0xf8,

    /* U+003A ":" */
    0xf0, 0xf,

    /* U+003B ";" */
    0xf0, 0xf, 0x60,

    /* U+003C "<" */
    0x7, 0x1f, 0x7c, 0xf0, 0xe0, 0xf0, 0x7c, 0x1f,
    0x7,

    /* U+003D "=" */
    0xff, 0xf0, 0x3f, 0xfc,

    /* U+003E ">" */
    0xe0, 0xf8, 0x3e, 0xf, 0x7, 0xf, 0x3e, 0xf8,
    0xe0,

    /* U+003F "?" */
    0x7b, 0xfc, 0xc7, 0x38, 0xc3, 0x0, 0x30, 0xc0,

    /* U+0040 "@" */
    0x3f, 0x8f, 0xfb, 0x83, 0xe7, 0xbd, 0xf7, 0xb6,
    0xf7, 0xde, 0x6e, 0xe0, 0xf, 0xf0, 0xfc, 0x0,

    /* U+0041 "A" */
    0x10, 0x71, 0xf7, 0x7c, 0x78, 0xff, 0xff, 0xc7,
    0x8c,

    /* U+0042 "B" */
    0xfd, 0xff, 0x1e, 0x3f, 0xdf, 0xf1, 0xe3, 0xff,
    0xf8,

    /* U+0043 "C" */
    0x7d, 0xff, 0x9e, 0xc, 0x18, 0x30, 0x73, 0xfe,
    0xf8,

    /* U+0044 "D" */
    0xfd, 0xff, 0x3e, 0x3c, 0x78, 0xf1, 0xe7, 0xff,
    0xf8,

    /* U+0045 "E" */
    0xff, 0xfc, 0x30, 0xfb, 0xec, 0x30, 0xff, 0xf0,

    /* U+0046 "F" */
    0xff, 0xfc, 0x30, 0xfb, 0xec, 0x30, 0xc3, 0x0,

    /* U+0047 "G" */
    0x7d, 0xff, 0x9e, 0xd, 0xfb, 0xf1, 0xf3, 0xfe,
    0xf8,

    /* U+0048 "H" */
    0xc7, 0x8f, 0x1e, 0x3f, 0xff, 0xf1, 0xe3, 0xc7,
    0x8c,

    /* U+0049 "I" */
    0xff, 0xff, 0xf0,

    /* U+004A "J" */
    0xc, 0x30, 0xc3, 0xc, 0x30, 0xf7, 0xfd, 0xe0,

    /* U+004B "K" */
    0xcf, 0x3c, 0xf6, 0xf3, 0xed, 0xf3, 0xcf, 0x30,

    /* U+004C "L" */
    0xc6, 0x31, 0x8c, 0x63, 0x18, 0xff, 0xc0,

    /* U+004D "M" */
    0xc1, 0xf1, 0xfd, 0xff, 0xfd, 0xde, 0x4f, 0x7,
    0x83, 0xc1, 0xe0, 0xc0,

    /* U+004E "N" */
    0xe3, 0xe3, 0xf3, 0xf3, 0xfb, 0xdb, 0xdf, 0xcf,
    0xcf, 0xc7,

    /* U+004F "O" */
    0x7d, 0xff, 0xbe, 0x3c, 0x78, 0xf1, 0xf7, 0xfe,
    0xf8,

    /* U+0050 "P" */
    0xfd, 0xff, 0x1e, 0x3c, 0x7f, 0xff, 0x60, 0xc1,
    0x80,

    /* U+0051 "Q" */
    0x7d, 0xff, 0xbe, 0x3c, 0x78, 0xf1, 0xf7, 0xfe,
    0xf0, 0x78, 0x70,

    /* U+0052 "R" */
    0xfd, 0xff, 0x1e, 0x3c, 0x7f, 0xbf, 0xe3, 0xc7,
    0x8c,

    /* U+0053 "S" */
    0x7d, 0xff, 0x1e, 0xf, 0xcf, 0xc1, 0xe3, 0xfe,
    0xf8,

    /* U+0054 "T" */
    0xff, 0xf3, 0xc, 0x30, 0xc3, 0xc, 0x30, 0xc0,

    /* U+0055 "U" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xf1, 0xf7, 0xfe,
    0xf8,

    /* U+0056 "V" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xfb, 0xbe, 0x38,
    0x20,

    /* U+0057 "W" */
    0xcc, 0xf3, 0x3c, 0xcf, 0x33, 0xcc, 0xf3, 0x3c,
    0xcf, 0xff, 0x73, 0x88, 0x40,

    /* U+0058 "X" */
    0xc7, 0x8f, 0xbb, 0xe3, 0x8f, 0xbb, 0xe3, 0xc7,
    0x8c,

    /* U+0059 "Y" */
    0xc3, 0xc3, 0xc3, 0xc3, 0xe7, 0x7e, 0x3c, 0x18,
    0x18, 0x18,

    /* U+005A "Z" */
    0xff, 0xff, 0x7, 0xe, 0x1c, 0x38, 0x70, 0xe0,
    0xff, 0xff,

    /* U+005B "[" */
    0xfc, 0xcc, 0xcc, 0xcc, 0xcc, 0xf0,

    /* U+005C "\\" */
    0xc6, 0x30, 0xc6, 0x30, 0xc6, 0x30, 0xc6, 0x30,

    /* U+005D "]" */
    0xf3, 0x33, 0x33, 0x33, 0x33, 0xf0,

    /* U+005E "^" */
    0x38, 0xfb, 0xbe, 0x30,

    /* U+005F "_" */
    0xff, 0xfc,

    /* U+0060 "`" */
    0x99, 0x80,

    /* U+0061 "a" */
    0x7d, 0xfc, 0x1b, 0xff, 0xf8, 0xff, 0xbb,

    /* U+0062 "b" */
    0xc1, 0x83, 0x77, 0xfc, 0x78, 0xf1, 0xe3, 0xff,
    0xf8,

    /* U+0063 "c" */
    0x7d, 0xff, 0x1e, 0xc, 0x18, 0xff, 0xbe,

    /* U+0064 "d" */
    0x6, 0xd, 0xff, 0xfc, 0x78, 0xf1, 0xe3, 0xfe,
    0xec,

    /* U+0065 "e" */
    0x7d, 0xff, 0x1f, 0xff, 0xf8, 0x3f, 0xbe,

    /* U+0066 "f" */
    0x3b, 0xd9, 0xff, 0xb1, 0x8c, 0x63, 0x0,

    /* U+0067 "g" */
    0x7f, 0xff, 0x1e, 0x3c, 0x7f, 0xdd, 0x83, 0xfe,
    0xf8,

    /* U+0068 "h" */
    0xc1, 0x83, 0x77, 0xfc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8c,

    /* U+0069 "i" */
    0xf3, 0xff, 0xf0,

    /* U+006A "j" */
    0x6c, 0x36, 0xdb, 0x6f, 0xe0,

    /* U+006B "k" */
    0xc3, 0xc, 0xf3, 0xdb, 0xcd, 0xb3, 0xcf, 0x30,

    /* U+006C "l" */
    0xff, 0xff, 0xf0,

    /* U+006D "m" */
    0xd9, 0xbf, 0xfc, 0xcf, 0x33, 0xcc, 0xf3, 0x3c,
    0xcf, 0x33,

    /* U+006E "n" */
    0xdd, 0xff, 0x1e, 0x3c, 0x78, 0xf1, 0xe3,

    /* U+006F "o" */
    0x7d, 0xff, 0x1e, 0x3c, 0x78, 0xff, 0xbe,

    /* U+0070 "p" */
    0xdd, 0xff, 0x1e, 0x3c, 0x78, 0xff, 0xfe, 0xc1,
    0x80,

    /* U+0071 "q" */
    0x7f, 0xff, 0x1e, 0x3c, 0x78, 0xff, 0xbb, 0x6,
    0xc,

    /* U+0072 "r" */
    0xdb, 0xfe, 0xb0, 0xc3, 0xc, 0x30,

    /* U+0073 "s" */
    0x7b, 0xfc, 0x3e, 0x7c, 0x3f, 0xde,

    /* U+0074 "t" */
    0x23, 0x19, 0xff, 0xb1, 0x8c, 0x79, 0xc0,

    /* U+0075 "u" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xff, 0xbb,

    /* U+0076 "v" */
    0xc7, 0x8f, 0x1e, 0x3e, 0xef, 0x8e, 0x8,

    /* U+0077 "w" */
    0xcc, 0xf3, 0x3c, 0xcf, 0x33, 0xcc, 0xfb, 0x77,
    0xf8, 0xcc,

    /* U+0078 "x" */
    0xc7, 0xdd, 0xf1, 0xc7, 0xdd, 0xf1, 0xe3,

    /* U+0079 "y" */
    0xcf, 0x3c, 0xf3, 0xed, 0xf3, 0x9c, 0xe3, 0x0,

    /* U+007A "z" */
    0xff, 0xfc, 0x38, 0xe3, 0x8e, 0x3f, 0xff,

    /* U+007B "{" */
    0x36, 0x66, 0x6c, 0xc6, 0x66, 0x63,

    /* U+007C "|" */
    0xff, 0xff, 0xff,

    /* U+007D "}" */
    0xc6, 0x66, 0x63, 0x36, 0x66, 0x6c,

    /* U+007E "~" */
    0x73, 0xff, 0xfc, 0xe0,

    /* U+00B0 "°" */
    0x31, 0xec, 0xf3, 0x78, 0xc0,

    /* U+00BF "¿" */
    0x30, 0xc0, 0xc, 0x31, 0xce, 0x33, 0xfd, 0xe0,

    /* U+00C0 "À" */
    0x20, 0x60, 0x60, 0x1, 0x7, 0x1f, 0x77, 0xc7,
    0x8f, 0xff, 0xfc, 0x78, 0xc0,

    /* U+00C1 "Á" */
    0x8, 0x30, 0x40, 0x1, 0x7, 0x1f, 0x77, 0xc7,
    0x8f, 0xff, 0xfc, 0x78, 0xc0,

    /* U+00C2 "Â" */
    0x10, 0x71, 0xb0, 0x1, 0x7, 0x1f, 0x77, 0xc7,
    0x8f, 0xff, 0xfc, 0x78, 0xc0,

    /* U+00C3 "Ã" */
    0x20, 0xe9, 0x70, 0x40, 0x2, 0xe, 0x3e, 0xef,
    0x8f, 0x1f, 0xff, 0xf8, 0xf1, 0x80,

    /* U+00C4 "Ä" */
    0x6c, 0xd8, 0x0, 0x83, 0x8f, 0xbb, 0xe3, 0xc7,
    0xff, 0xfe, 0x3c, 0x60,

    /* U+00C5 "Å" */
    0x38, 0x50, 0xe0, 0x1, 0x7, 0x1f, 0x77, 0xc7,
    0x8f, 0xff, 0xfc, 0x78, 0xc0,

    /* U+00C6 "Æ" */
    0x13, 0xf3, 0xbf, 0x7f, 0xe, 0xf0, 0xc7, 0xec,
    0x7e, 0xff, 0xf, 0xf0, 0xc7, 0xfc, 0x7f,

    /* U+00C7 "Ç" */
    0x7d, 0xff, 0x9e, 0xc, 0x18, 0x30, 0x73, 0xfe,
    0xf8, 0x40, 0x41, 0x83, 0x0,

    /* U+00C8 "È" */
    0x20, 0xc1, 0x80, 0xff, 0xfc, 0x30, 0xfb, 0xec,
    0x30, 0xff, 0xf0,

    /* U+00C9 "É" */
    0x8, 0x61, 0x0, 0xff, 0xfc, 0x30, 0xfb, 0xec,
    0x30, 0xff, 0xf0,

    /* U+00CA "Ê" */
    0x10, 0xe6, 0xc0, 0xff, 0xfc, 0x30, 0xfb, 0xec,
    0x30, 0xff, 0xf0,

    /* U+00CB "Ë" */
    0x6d, 0xb0, 0x3f, 0xff, 0xc, 0x3e, 0xfb, 0xc,
    0x3f, 0xfc,

    /* U+00CC "Ì" */
    0x99, 0x8d, 0xb6, 0xdb, 0x6d, 0x80,

    /* U+00CD "Í" */
    0x2d, 0xd, 0xb6, 0xdb, 0x6d, 0x80,

    /* U+00CE "Î" */
    0x6f, 0x90, 0x66, 0x66, 0x66, 0x66, 0x66,

    /* U+00CF "Ï" */
    0xcf, 0x30, 0xc, 0x30, 0xc3, 0xc, 0x30, 0xc3,
    0xc, 0x30,

    /* U+00D0 "Ð" */
    0x7e, 0x7f, 0x67, 0x63, 0xfb, 0xfb, 0x63, 0x67,
    0x7f, 0x7e,

    /* U+00D1 "Ñ" */
    0x10, 0x3a, 0x2e, 0x4, 0x0, 0xe3, 0xe3, 0xf3,
    0xf3, 0xfb, 0xdb, 0xdf, 0xcf, 0xcf, 0xc7,

    /* U+00D2 "Ò" */
    0x20, 0x60, 0x60, 0x7, 0xdf, 0xfb, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00D3 "Ó" */
    0x8, 0x30, 0x40, 0x7, 0xdf, 0xfb, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00D4 "Ô" */
    0x10, 0x71, 0xb0, 0x7, 0xdf, 0xfb, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00D5 "Õ" */
    0x20, 0xe9, 0x70, 0x40, 0xf, 0xbf, 0xf7, 0xc7,
    0x8f, 0x1e, 0x3e, 0xff, 0xdf, 0x0,

    /* U+00D6 "Ö" */
    0x6c, 0xd8, 0x3, 0xef, 0xfd, 0xf1, 0xe3, 0xc7,
    0x8f, 0xbf, 0xf7, 0xc0,

    /* U+00D7 "×" */
    0x45, 0xdd, 0xf1, 0xc7, 0xdd, 0xd1, 0x0,

    /* U+00D8 "Ø" */
    0x1f, 0x7, 0xf0, 0xef, 0x98, 0xe3, 0x78, 0x7b,
    0x1c, 0x67, 0xdc, 0x3f, 0x83, 0xe0,

    /* U+00D9 "Ù" */
    0x20, 0x60, 0x60, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00DA "Ú" */
    0x8, 0x30, 0x40, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00DB "Û" */
    0x10, 0x71, 0xb0, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0x1f, 0x7f, 0xef, 0x80,

    /* U+00DC "Ü" */
    0x6c, 0xd8, 0x6, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0xbf, 0xf7, 0xc0,

    /* U+00DD "Ý" */
    0x4, 0xc, 0x8, 0x0, 0xc3, 0xc3, 0xc3, 0xc3,
    0xe7, 0x7e, 0x3c, 0x18, 0x18, 0x18,

    /* U+00DE "Þ" */
    0xc1, 0x83, 0xf7, 0xfc, 0x78, 0xff, 0x7e, 0xc1,
    0x80,

    /* U+00DF "ß" */
    0x7d, 0xff, 0x1e, 0x3d, 0xdb, 0xf1, 0xe3, 0xdf,
    0xb8,

    /* U+00E0 "à" */
    0x20, 0x60, 0x60, 0x7, 0xdf, 0xc1, 0xbf, 0xff,
    0x8f, 0xfb, 0xb0,

    /* U+00E1 "á" */
    0x8, 0x30, 0xc0, 0x7, 0xdf, 0xc1, 0xbf, 0xff,
    0x8f, 0xfb, 0xb0,

    /* U+00E2 "â" */
    0x10, 0x71, 0xb0, 0x7, 0xdf, 0xc1, 0xbf, 0xff,
    0x8f, 0xfb, 0xb0,

    /* U+00E3 "ã" */
    0x20, 0xe9, 0x70, 0x40, 0xf, 0xbf, 0x83, 0x7f,
    0xff, 0x1f, 0xf7, 0x60,

    /* U+00E4 "ä" */
    0x6c, 0xd8, 0x3, 0xef, 0xe0, 0xdf, 0xff, 0xc7,
    0xfd, 0xd8,

    /* U+00E5 "å" */
    0x38, 0x50, 0xe0, 0x7, 0xdf, 0xc1, 0xbf, 0xff,
    0x8f, 0xfb, 0xb0,

    /* U+00E6 "æ" */
    0x7d, 0xdf, 0xfc, 0x19, 0xbf, 0xff, 0xff, 0x9c,
    0x3f, 0xfb, 0xbe,

    /* U+00E7 "ç" */
    0x7d, 0xff, 0x1e, 0xc, 0x18, 0xff, 0xbe, 0x10,
    0x10, 0x60, 0xc0,

    /* U+00E8 "è" */
    0x20, 0x60, 0x60, 0x7, 0xdf, 0xf1, 0xff, 0xff,
    0x83, 0xfb, 0xe0,

    /* U+00E9 "é" */
    0x8, 0x30, 0xc0, 0x7, 0xdf, 0xf1, 0xff, 0xff,
    0x83, 0xfb, 0xe0,

    /* U+00EA "ê" */
    0x10, 0x71, 0xb0, 0x7, 0xdf, 0xf1, 0xff, 0xff,
    0x83, 0xfb, 0xe0,

    /* U+00EB "ë" */
    0x6c, 0xd8, 0x3, 0xef, 0xf8, 0xff, 0xff, 0xc1,
    0xfd, 0xf0,

    /* U+00EC "ì" */
    0x99, 0x81, 0xb6, 0xdb, 0x60,

    /* U+00ED "í" */
    0x2f, 0x1, 0xb6, 0xdb, 0x60,

    /* U+00EE "î" */
    0x6f, 0x90, 0x6, 0x66, 0x66, 0x66,

    /* U+00EF "ï" */
    0xcf, 0x30, 0x0, 0x30, 0xc3, 0xc, 0x30, 0xc3,
    0x0,

    /* U+00F0 "ð" */
    0x14, 0x70, 0x70, 0x77, 0xff, 0xf1, 0xe3, 0xfe,
    0xf8,

    /* U+00F1 "ñ" */
    0x20, 0xe9, 0x70, 0x40, 0x1b, 0xbf, 0xe3, 0xc7,
    0x8f, 0x1e, 0x3c, 0x60,

    /* U+00F2 "ò" */
    0x20, 0x60, 0x60, 0x7, 0xdf, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xe0,

    /* U+00F3 "ó" */
    0x8, 0x30, 0xc0, 0x7, 0xdf, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xe0,

    /* U+00F4 "ô" */
    0x10, 0x71, 0xb0, 0x7, 0xdf, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xe0,

    /* U+00F5 "õ" */
    0x20, 0xe9, 0x70, 0x40, 0xf, 0xbf, 0xe3, 0xc7,
    0x8f, 0x1f, 0xf7, 0xc0,

    /* U+00F6 "ö" */
    0x6c, 0xd8, 0x3, 0xef, 0xf8, 0xf1, 0xe3, 0xc7,
    0xfd, 0xf0,

    /* U+00F7 "÷" */
    0x30, 0xc0, 0x3f, 0xfc, 0x3, 0xc,

    /* U+00F8 "ø" */
    0x3e, 0xbf, 0xd8, 0xcd, 0xe7, 0xb3, 0x1b, 0xfd,
    0x7c,

    /* U+00F9 "ù" */
    0x20, 0x60, 0x60, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xb0,

    /* U+00FA "ú" */
    0x8, 0x30, 0xc0, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xb0,

    /* U+00FB "û" */
    0x10, 0x71, 0xb0, 0xc, 0x78, 0xf1, 0xe3, 0xc7,
    0x8f, 0xfb, 0xb0,

    /* U+00FC "ü" */
    0x6c, 0xd8, 0x6, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0xfd, 0xd8,

    /* U+00FD "ý" */
    0x8, 0x63, 0x0, 0xcf, 0x3c, 0xf3, 0xed, 0xf3,
    0x9c, 0xe3, 0x0,

    /* U+00FE "þ" */
    0xc1, 0x83, 0x77, 0xfc, 0x78, 0xf1, 0xe3, 0xff,
    0xfb, 0x6, 0x0,

    /* U+00FF "ÿ" */
    0xcf, 0x30, 0x0, 0xcf, 0x3c, 0xf3, 0xed, 0xf3,
    0x9c, 0xe3, 0x0,

    /* U+011F "ğ" */
    0x22, 0x7c, 0x70, 0x7, 0xff, 0xf1, 0xe3, 0xc7,
    0xfd, 0xd8, 0x3f, 0xef, 0x80,

    /* U+0130 "İ" */
    0xf3, 0xff, 0xff, 0xc0,

    /* U+0131 "ı" */
    0xff, 0xfc,

    /* U+015E "Ş" */
    0x7d, 0xff, 0x1e, 0xf, 0xcf, 0xc1, 0xe3, 0xfe,
    0xf8, 0x40, 0x41, 0x83, 0x0,

    /* U+015F "ş" */
    0x7b, 0xfc, 0x3e, 0x7c, 0x3f, 0xde, 0x20, 0x43,
    0xc
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 64, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 48, .box_w = 2, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 4, .adv_w = 96, .box_w = 5, .box_h = 3, .ofs_x = 0, .ofs_y = 7},
    {.bitmap_index = 6, .adv_w = 192, .box_w = 11, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 20, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 31, .adv_w = 192, .box_w = 11, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 45, .adv_w = 176, .box_w = 10, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 58, .adv_w = 48, .box_w = 2, .box_h = 3, .ofs_x = 0, .ofs_y = 7},
    {.bitmap_index = 59, .adv_w = 80, .box_w = 4, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 65, .adv_w = 80, .box_w = 4, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 71, .adv_w = 96, .box_w = 5, .box_h = 4, .ofs_x = 0, .ofs_y = 6},
    {.bitmap_index = 74, .adv_w = 112, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 2},
    {.bitmap_index = 79, .adv_w = 48, .box_w = 2, .box_h = 4, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 80, .adv_w = 112, .box_w = 6, .box_h = 2, .ofs_x = 0, .ofs_y = 4},
    {.bitmap_index = 82, .adv_w = 48, .box_w = 2, .box_h = 2, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 83, .adv_w = 96, .box_w = 5, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 91, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 99, .adv_w = 64, .box_w = 3, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 103, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 112, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 121, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 129, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 137, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 146, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 154, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 163, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 172, .adv_w = 48, .box_w = 2, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 174, .adv_w = 48, .box_w = 2, .box_h = 10, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 177, .adv_w = 144, .box_w = 8, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 186, .adv_w = 112, .box_w = 6, .box_h = 5, .ofs_x = 0, .ofs_y = 2},
    {.bitmap_index = 190, .adv_w = 144, .box_w = 8, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 199, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 207, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 223, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 232, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 241, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 250, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 259, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 267, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 275, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 284, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 293, .adv_w = 48, .box_w = 2, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 296, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 304, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 312, .adv_w = 96, .box_w = 5, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 319, .adv_w = 160, .box_w = 9, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 331, .adv_w = 144, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 341, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 350, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 359, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 370, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 379, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 388, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 396, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 405, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 414, .adv_w = 176, .box_w = 10, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 427, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 436, .adv_w = 144, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 446, .adv_w = 144, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 456, .adv_w = 80, .box_w = 4, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 462, .adv_w = 96, .box_w = 5, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 470, .adv_w = 80, .box_w = 4, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 476, .adv_w = 128, .box_w = 7, .box_h = 4, .ofs_x = 0, .ofs_y = 5},
    {.bitmap_index = 480, .adv_w = 128, .box_w = 7, .box_h = 2, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 482, .adv_w = 48, .box_w = 3, .box_h = 3, .ofs_x = 0, .ofs_y = 9},
    {.bitmap_index = 484, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 491, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 500, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 507, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 516, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 523, .adv_w = 96, .box_w = 5, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 530, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 539, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 548, .adv_w = 48, .box_w = 2, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 551, .adv_w = 64, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 556, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 564, .adv_w = 48, .box_w = 2, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 567, .adv_w = 176, .box_w = 10, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 577, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 584, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 591, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 600, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 609, .adv_w = 112, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 615, .adv_w = 112, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 621, .adv_w = 96, .box_w = 5, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 628, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 635, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 642, .adv_w = 176, .box_w = 10, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 652, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 659, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 667, .adv_w = 128, .box_w = 7, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 674, .adv_w = 80, .box_w = 4, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 680, .adv_w = 48, .box_w = 2, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 683, .adv_w = 80, .box_w = 4, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 689, .adv_w = 128, .box_w = 7, .box_h = 4, .ofs_x = 0, .ofs_y = 3},
    {.bitmap_index = 693, .adv_w = 112, .box_w = 6, .box_h = 6, .ofs_x = 0, .ofs_y = 6},
    {.bitmap_index = 698, .adv_w = 112, .box_w = 6, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 706, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 719, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 732, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 745, .adv_w = 128, .box_w = 7, .box_h = 15, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 759, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 771, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 784, .adv_w = 208, .box_w = 12, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 799, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = -4},
    {.bitmap_index = 812, .adv_w = 112, .box_w = 6, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 823, .adv_w = 112, .box_w = 6, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 834, .adv_w = 112, .box_w = 6, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 845, .adv_w = 112, .box_w = 6, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 855, .adv_w = 48, .box_w = 3, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 861, .adv_w = 48, .box_w = 3, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 867, .adv_w = 64, .box_w = 4, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 874, .adv_w = 64, .box_w = 6, .box_h = 13, .ofs_x = -1, .ofs_y = 0},
    {.bitmap_index = 884, .adv_w = 144, .box_w = 8, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 894, .adv_w = 144, .box_w = 8, .box_h = 15, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 909, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 922, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 935, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 948, .adv_w = 128, .box_w = 7, .box_h = 15, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 962, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 974, .adv_w = 128, .box_w = 7, .box_h = 7, .ofs_x = 0, .ofs_y = 1},
    {.bitmap_index = 981, .adv_w = 192, .box_w = 11, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 995, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1008, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1021, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1034, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1046, .adv_w = 144, .box_w = 8, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1060, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1069, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1078, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1089, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1100, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1111, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1123, .adv_w = 128, .box_w = 7, .box_h = 11, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1133, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1144, .adv_w = 192, .box_w = 11, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1155, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = -4},
    {.bitmap_index = 1166, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1177, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1188, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1199, .adv_w = 128, .box_w = 7, .box_h = 11, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1209, .adv_w = 48, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1214, .adv_w = 48, .box_w = 3, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1219, .adv_w = 64, .box_w = 4, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1225, .adv_w = 64, .box_w = 6, .box_h = 11, .ofs_x = -1, .ofs_y = 0},
    {.bitmap_index = 1234, .adv_w = 128, .box_w = 7, .box_h = 10, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1243, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1255, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1266, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1277, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1288, .adv_w = 128, .box_w = 7, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1300, .adv_w = 128, .box_w = 7, .box_h = 11, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1310, .adv_w = 112, .box_w = 6, .box_h = 8, .ofs_x = 0, .ofs_y = 1},
    {.bitmap_index = 1316, .adv_w = 160, .box_w = 9, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1325, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1336, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1347, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1358, .adv_w = 128, .box_w = 7, .box_h = 11, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1368, .adv_w = 112, .box_w = 6, .box_h = 14, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 1379, .adv_w = 128, .box_w = 7, .box_h = 12, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 1390, .adv_w = 112, .box_w = 6, .box_h = 14, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 1401, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 1414, .adv_w = 48, .box_w = 2, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1418, .adv_w = 48, .box_w = 2, .box_h = 7, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1420, .adv_w = 128, .box_w = 7, .box_h = 14, .ofs_x = 0, .ofs_y = -4},
    {.bitmap_index = 1433, .adv_w = 112, .box_w = 6, .box_h = 12, .ofs_x = 0, .ofs_y = -4}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_3[] = {
    0x0, 0x11, 0x12, 0x3f, 0x40
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 176, .range_length = 1, .glyph_id_start = 96,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 191, .range_length = 65, .glyph_id_start = 97,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 287, .range_length = 65, .glyph_id_start = 162,
        .unicode_list = unicode_list_3, .glyph_id_ofs_list = NULL, .list_length = 5, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 4,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};

extern const lv_font_t aura_symbols;


/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t aura_pixel_16 = {
#else
lv_font_t aura_pixel_16 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 19,          /*The maximum line height required by the font*/
    .base_line = 4,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = &aura_symbols,
#endif
    .user_data = NULL,
};



#endif /*#if AURA_PIXEL_16*/


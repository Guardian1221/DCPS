#ifndef FONT3X5_H
#define FONT3X5_H
#include <stdint.h>
#define G(a, b, c, d, e) \
    (uint16_t)(((a) << 12) | ((b) << 9) | ((c) << 6) | ((d) << 3) | (e))
static const uint16_t font3x5_az[26] = {
    G(2,5,7,5,5), G(6,5,6,5,6), G(3,4,4,4,3), G(6,5,5,5,6), G(7,4,6,4,7),
    G(7,4,6,4,4), G(3,4,5,5,3), G(5,5,7,5,5), G(7,2,2,2,7), G(1,1,1,5,2),
    G(5,5,6,5,5), G(4,4,4,4,7), G(5,7,7,5,5), G(6,5,5,5,5), G(2,5,5,5,2),
    G(6,5,6,4,4), G(2,5,5,7,3), G(6,5,6,5,5), G(3,4,2,1,6), G(7,2,2,2,2),
    G(5,5,5,5,7), G(5,5,5,5,2), G(5,5,7,7,5), G(5,5,2,5,5), G(5,5,2,2,2),
    G(7,1,2,4,7)
};
static const uint16_t font3x5_09[10] = {
    G(7,5,5,5,7), G(2,6,2,2,7), G(6,1,2,4,7), G(6,1,2,1,6), G(5,5,7,1,1),
    G(7,4,6,1,6), G(3,4,7,5,7), G(7,1,2,2,2), G(7,5,7,5,7), G(7,5,7,1,6)
};
static uint16_t font3x5_glyph(char ch)
{
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch >= 'A' && ch <= 'Z') return font3x5_az[ch - 'A'];
    if (ch >= '0' && ch <= '9') return font3x5_09[ch - '0'];
    if (ch == ':') return G(0,2,0,2,0);
    if (ch == '-') return G(0,0,7,0,0);
    if (ch == '.') return G(0,0,0,0,2);
    return 0;
}

static int font3x5_px(uint16_t g, int col, int row)
{
    return (g >> ((4 - row) * 3 + (2 - col))) & 1;
}
#endif

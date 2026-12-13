#include "font.hh"

// The bottom tile pair begins after both of the top tiles.
static inline u32 * NextGlyphTileRow(u32 * row, u32 line)
{
    if (line == FONT_TILE_ROWS)
        row += FONT_TILE_ROWS;
    return row;
}

extern "C" SECTION(".text.iwram") void DrawGlyph2Tile(FontDoubleWidthGlyph const * glyph, FontGlyphTiles * destination)
{
    u8 const * source = reinterpret_cast<u8 const *>(glyph);
    u32 * row = *destination;
    // Keep the row counter independent of the preceding shadow, even at zero.
    register u32 previous_right asm("r9") = 0;
    u32 previous_left = 0;
    register u32 line asm("r5") = 0;
    asm ("" : "+r"(line));
    u32 const blank = line;

    do {
        row[FONT_TILE_ROWS] = blank;
        ++line;
        *row = blank;
        ++row;
    } while (line <= 1);

    // Load each aligned word once, then shift out completed rows.
    u32 packet;
    u32 last_right_shift;
    u32 last_left_edge;
    do {
        // Keep the left ink in ip during the two conditional pixel updates.
        register u32 pixel asm("r1") = 1;
        u32 bit = 0x80;
        register u32 left asm("r12") = 0;
        u32 right = 0;
        if ((reinterpret_cast<uptr>(source) & 3) == 0)
            packet = *reinterpret_cast<u32 const *>(source);
        else
            packet >>= 16;
        source += 2;

        register u32 previous_left_edge asm("r7") = previous_left >> 28;
        previous_right <<= 4;
        u32 previous_left_shadow = previous_left << 4;

        do {
            if ((packet & bit) != 0)
                left |= pixel;
            if ((packet & (bit << 8)) != 0)
                right |= pixel;
            pixel <<= 4;
            bit >>= 1;
        } while (bit != 0);

        // Carry the overflow pixel from the left tile into the right tile.
        // Separate the shifts so the carry and shadow survive the row stores.
        u32 spill = left >> 28;
        asm ("" : "+r"(spill));
        right = spill | (right << 4);
        left <<= 4;
        register u32 shifted_right asm("r8") = right << 4;
        asm ("" : "+r"(shifted_right));
        register u32 offset_right asm("r2") = shifted_right | previous_left_edge;

        // Reuse the edge register after combining the previous row.
        previous_left_edge = left >> 28;
        register u32 offset_left asm("r3") = previous_left_edge | previous_right;
        register u32 right_shadow asm("r3") = (offset_right | offset_left) & ~right;
        register u32 composite_right asm("r1") = right | (right_shadow << 1);
        previous_right = right;
        ++line;
        register u32 left_shadow asm("r3") = (previous_left_shadow | (left << 4)) & ~left;
        row[FONT_TILE_ROWS] = composite_right;
        *row = left | (left_shadow << 1);
        ++row;
        previous_left = left;
        row = NextGlyphTileRow(row, line);
        last_right_shift = shifted_right;
        last_left_edge = previous_left_edge;
    } while (line <= 13);

    u32 right_bottom = last_right_shift | last_left_edge;
    // Reuse the previous row register for the final clear.
    register u32 fill asm("r9") = 0;
    right_bottom <<= 1;
    u32 bottom_shadow = previous_left << 5;
    row[FONT_TILE_ROWS] = right_bottom;
    ++line;
    *row = bottom_shadow;
    ++row;
    row = NextGlyphTileRow(row, line);
    if (line <= 15) {
        register u32 zero asm("r2") = fill;
        do {
            row[FONT_TILE_ROWS] = zero;
            ++line;
            *row = zero;
            ++row;
            row = NextGlyphTileRow(row, line);
        } while (line <= 15);
    }
}

extern "C" SECTION(".text.iwram") void DrawGlyph1Tile(FontSingleWidthGlyph const * glyph, FontGlyphTiles * destination)
{
    u8 const * source = reinterpret_cast<u8 const *>(glyph);
    u32 * row = *destination;
    u32 line = 0;
    // Separate the initial shadow from the loop counter.
    u32 previous = 0;
    asm ("" : "+r"(previous));

    do {
        row[FONT_TILE_ROWS] = 0;
        ++line;
        *row = 0;
        ++row;
    } while (line <= 1);

    // Load each aligned word once, then shift out completed rows.
    u32 packet;
    u32 edge;
    register u32 bit asm("r6");
    do {
        u32 pixel = 1;
        bit = 0x80;
        register u32 foreground asm("r12") = 0;
        if ((reinterpret_cast<uptr>(source) & 3) == 0)
            packet = *reinterpret_cast<u32 const *>(source);
        else
            packet >>= 8;
        ++source;

        u32 previous_edge = previous >> 28;
        u32 previous_shadow = previous << 4;

        do {
            if ((packet & bit) != 0)
                foreground |= pixel;
            pixel <<= 4;
            bit >>= 1;
        } while (bit != 0);

        // Leave one clear column and carry its shadow into the right tile.
        foreground <<= 4;
        register u32 shadow asm("r3") = (previous_shadow | (foreground << 4)) & ~foreground;
        previous = foreground;
        edge = foreground >> 28;
        // Keep the current ink separate from the saved row until both stores.
        asm ("" : "+r"(foreground));
        u32 right = (edge | previous_edge) << 1;
        u32 mixed = foreground | (shadow << 1);
        row[FONT_TILE_ROWS] = right;
        ++line;
        *row = mixed;
        ++row;
        row = NextGlyphTileRow(row, line);
    } while (line <= 13);

    register u32 right_bottom asm("r3") = edge << 1;
    register u32 bottom_shadow asm("r2") = previous << 5;
    // The exhausted bit mask supplies the zero for the final blank row.
    register u32 fill asm("r8") = bit;
    asm ("" : "+r"(fill));
    row[FONT_TILE_ROWS] = right_bottom;
    ++line;
    *row = bottom_shadow;
    ++row;
    row = NextGlyphTileRow(row, line);
    if (line <= 15) {
        register u32 zero asm("r2") = fill;
        do {
            row[FONT_TILE_ROWS] = zero;
            ++line;
            *row = zero;
            ++row;
            row = NextGlyphTileRow(row, line);
        } while (line <= 15);
    }
}

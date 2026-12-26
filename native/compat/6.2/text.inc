// RL-01/RL-31: MeasureTextEx and MeasureTextCodepoints combine maxima from
// different lines and require a texture. Match DrawTextEx's advances per line.
static Vector2 rlb_compat_measure(Font font, const char *text, const int *points, size_t count,
                                  float size, float spacing, int line_spacing)
{
    if (!IsFontValid(font) || (text ? !*text : !count)) return (Vector2){0};
    float scale = size/font.baseSize, width = 0;
    Vector2 bounds = { 0, size };
    bool first = true;
    while (text ? *text != 0 : count != 0) {
        int codepoint;
        if (text) {
            int bytes = 0;
            codepoint = GetCodepointNext(text, &bytes);
            text += bytes;
        } else {
            codepoint = *points++;
            count--;
        }
        if (codepoint == '\n') {
            if (width > bounds.x) bounds.x = width;
            width = 0;
            first = true;
            bounds.y += size + line_spacing;
        } else {
            int index = GetGlyphIndex(font, codepoint);
            int advance = font.glyphs[index].advanceX;
            if (!first) width += spacing;
            width += (advance ? (float)advance : font.recs[index].width)*scale;
            first = false;
        }
    }
    if (width > bounds.x) bounds.x = width;
    return bounds;
}

Vector2 rlb_compat_text_size(Font font, const char *text, float size, float spacing)
{
    return rlb_compat_measure(font, text, NULL, 0, size, spacing, 2);
}

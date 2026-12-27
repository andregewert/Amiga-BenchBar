/**
 * @file theme.c
 * @brief A theme: colours, frames, text styles and spaces (portable).
 */
#include <string.h>

#include "theme.h"

#define UNSET (-1)      /**< a value the file does not have */

/** The sections, in the order of enum ThemeElement. */
static const char *const sections[EL_SECTIONS] = {
    "Bar", "StartButton", "WindowButton", "ActiveButton", "HiddenButton", "AlertButton", "Clock",
    "Menu", "MenuSelected", "SearchField", "ContextMenu", "Hint", "Badge",
    "QuickLaunch", "Marker", "Switcher"
};

/** The element that has what another one lacks, or UNSET. */
static const signed char parents[EL_SECTIONS] = {
    UNSET, EL_BAR, EL_BAR, EL_BUTTON, EL_BUTTON, EL_BUTTON, EL_BAR, EL_BAR, EL_MENU, EL_MENU,
    UNSET, UNSET, UNSET, EL_BAR, UNSET, EL_MENU
};

/** The frames without a theme, UNSET: that of the parent. */
static const signed char frames[EL_SECTIONS] = {
    FRAME_RAISED, FRAME_RAISED, FRAME_RAISED, UNSET, FRAME_FLAT, UNSET, FRAME_RAISED,
    FRAME_RAISED, FRAME_NONE, FRAME_RAISED, FRAME_FLAT, FRAME_FLAT, FRAME_NONE,
    FRAME_NONE, FRAME_NONE, UNSET
};

/** The keys for the colours, in the order of enum ThemeColor. */
static const char *const color_keys[COL_COUNT] = {
    "Background", "Light", "Dark", "Text", "Effect", "Cursor"
};

/** The words for enum ThemeFrame. */
static const char *const frame_words[FRAME_COUNT] = { "none", "flat", "raised", "double" };

/** The words for enum ThemeMarker. */
static const char *const marker_words[MARKER_COUNT] = { "none", "dot", "line" };

/** The words for STYLE_..., in the order of their bits. */
static const char *const style_words[] = { "bold", "italic", "shadow", "outline" };

/**
 * @brief Test for a space or tab, or the CR of a foreign text file.
 * @param c The character.
 * @return Non-zero if it is one.
 */
static int blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/**
 * @brief Convert a letter to lower case (ASCII).
 * @param c The character.
 * @return The converted character.
 */
static int lower(char c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/**
 * @brief Compare a part of the text with a word, without case (ASCII).
 * @param from Start of the part.
 * @param to Its end.
 * @param word The word.
 * @return Non-zero if they are equal.
 */
static int same(const char *from, const char *to, const char *word)
{
    for (; from < to && *word; from++, word++) {
        if (lower(*from) != lower(*word)) return 0;
    }
    return from == to && !*word;
}

/**
 * @brief Read a colour.
 * @param from Start of the value.
 * @param to Its end.
 * @param[out] value The colour; stays if the value is not "#RRGGBB" or "screen".
 */
static void read_color(const char *from, const char *to, long *value)
{
    long n = 0;

    if (same(from, to, "screen")) *value = THEME_SCREEN;
    if (to - from != 7 || *from != '#') return;
    while (++from < to) {
        int c = lower(*from);

        if (c >= '0' && c <= '9') c -= '0';
        else if (c >= 'a' && c <= 'f') c -= 'a' - 10;
        else return;
        n = n << 4 | c;
    }
    *value = n;
}

/**
 * @brief Read a number and limit it.
 * @param from Start of the value.
 * @param to Its end.
 * @param max The largest number.
 * @param[out] value The number; stays if it is none.
 */
static void read_number(const char *from, const char *to, int max, int *value)
{
    int n = 0;

    if (from == to) return;
    for (; from < to; from++) {
        if (*from < '0' || *from > '9') return;
        if (n <= max) n = n * 10 + *from - '0';
    }
    *value = n > max ? max : n;
}

/**
 * @brief Read a space.
 * @param from Start of the value.
 * @param to Its end.
 * @param[out] value The space; stays if it is no number.
 */
static void read_space(const char *from, const char *to, int *value)
{
    read_number(from, to, THEME_SPACE_MAX, value);
}

/**
 * @brief Read the size of the icons.
 * @param from Start of the value.
 * @param to Its end.
 * @param[out] value The size; stays if it is not one of the possible ones.
 */
static void read_size(const char *from, const char *to, int *value)
{
    if (same(from, to, "16")) *value = 16;
    if (same(from, to, "24")) *value = 24;
    if (same(from, to, "32")) *value = 32;
}

/**
 * @brief Read a path.
 * @param from Start of the value.
 * @param to Its end.
 * @param[out] path The path, room for #THEME_PATH characters; stays if it is too long.
 */
static void read_path(const char *from, const char *to, char *path)
{
    if (to - from >= THEME_PATH) return;
    memset(path, 0, THEME_PATH);
    memcpy(path, from, to - from);
}

/**
 * @brief Read the styles of a text, unknown ones are ignored.
 * @param from Start of the value.
 * @param to Its end.
 * @return STYLE_...
 */
static int read_style(const char *from, const char *to)
{
    const char *end;
    int style = 0, i;

    for (; from < to; from = end + 1) {
        for (end = from; end < to && !blank(*end) && *end != ','; end++) ;
        for (i = 0; i < 4; i++) {
            if (same(from, end, style_words[i])) style |= 1 << i;
        }
    }
    return style;
}

/**
 * @brief Take over a line with a key and a value.
 * @param t The theme.
 * @param e The element of the section.
 * @param key Start of the key.
 * @param key_end Its end.
 * @param from Start of the value.
 * @param to Its end.
 */
static void read_key(Theme *t, int e, const char *key, const char *key_end, const char *from,
                     const char *to)
{
    ThemeLook *look = &t->look[e];
    int i;

    for (i = 0; i < COL_COUNT; i++) {
        if (i == COL_CURSOR && e != EL_SEARCH) continue;
        if (same(key, key_end, color_keys[i])) read_color(from, to, &look->color[i]);
    }
    /* only for what is inside the bar or the menu */
    if (same(key, key_end, color_keys[COL_BACK]) && same(from, to, "none") && e != EL_MENU &&
        (parents[e] != UNSET || e == EL_BADGE))
        look->color[COL_BACK] = THEME_NONE;
    if (same(key, key_end, "Frame")) {
        for (i = 0; i < FRAME_COUNT; i++) {
            if (same(from, to, frame_words[i])) look->frame = i;
        }
    }
    if (same(key, key_end, "Style")) look->style = read_style(from, to);
    if (same(key, key_end, "PaddingX")) read_space(from, to, &look->pad_x);
    if (same(key, key_end, "Opacity") && e != EL_BAR && e != EL_HINT && e != EL_BADGE &&
        e != EL_MARKER)
        read_number(from, to, 100, &look->opacity);
    if (e == EL_BAR) {
        if (same(key, key_end, "PaddingY")) read_space(from, to, &t->bar_pad_y);
        if (same(key, key_end, "Margin")) read_space(from, to, &t->bar_margin);
        if (same(key, key_end, "Spacing")) read_space(from, to, &t->bar_spacing);
        if (same(key, key_end, "IconSize")) read_size(from, to, &t->bar_icon);
        if (same(key, key_end, "Pattern")) read_path(from, to, t->bar_pattern);
    } else if (e == EL_MENU) {
        if (same(key, key_end, "PaddingY")) read_space(from, to, &t->menu_pad_y);
        if (same(key, key_end, "Margin")) read_space(from, to, &t->menu_margin);
        if (same(key, key_end, "IconSize")) read_size(from, to, &t->menu_icon);
        if (same(key, key_end, "Pattern")) read_path(from, to, t->menu_pattern);
    } else if (e == EL_CLOCK) {
        if (same(key, key_end, "IconSize")) read_size(from, to, &t->symbol_size);
    } else if (e == EL_BADGE && same(key, key_end, "Visible")) {
        if (same(from, to, "yes")) t->badge_visible = 1;
        if (same(from, to, "no")) t->badge_visible = 0;
    } else if (e == EL_BADGE && same(key, key_end, "Shape")) {
        if (same(from, to, "rectangle")) t->badge_round = 0;
        if (same(from, to, "round")) t->badge_round = 1;
    } else if (e == EL_MARKER) {
        if (same(key, key_end, "Shape")) {
            for (i = 0; i < MARKER_COUNT; i++) {
                if (same(from, to, marker_words[i])) t->marker = i;
            }
        }
        if (same(key, key_end, "Size")) read_space(from, to, &t->marker_size);
    } else if (e == EL_SEARCH) {
        if (same(key, key_end, "Pattern")) read_path(from, to, t->search_pattern);
    }
}

/**
 * @brief Read the lines of the file.
 * @param text The text.
 * @param t The theme.
 */
static void read_lines(const char *text, Theme *t)
{
    const char *next, *end, *equals, *key_end, *value;
    int e = UNSET, i, settings = 0;

    for (; *text; text = *next ? next + 1 : next) {
        for (next = text; *next && *next != '\n'; next++) ;
        for (end = next; end > text && blank(end[-1]); end--) ;
        while (text < end && blank(*text)) text++;
        if (text == end || *text == '#' || *text == ';') continue;
        if (*text == '[') {
            e = UNSET;
            settings = end[-1] == ']' && same(text + 1, end - 1, "Settings");
            for (i = 0; i < EL_SECTIONS; i++) {
                if (end[-1] == ']' && same(text + 1, end - 1, sections[i])) e = i;
            }
            continue;
        }
        if (settings) settings_suggest(text, &t->suggested);
        for (equals = text; equals < end && *equals != '='; equals++) ;
        if (e == UNSET || equals == end) continue;
        for (key_end = equals; key_end > text && blank(key_end[-1]); key_end--) ;
        for (value = equals + 1; value < end && blank(*value); value++) ;
        read_key(t, e, text, key_end, value, end);
    }
}

/**
 * @brief Mix a colour with black or white.
 * @param rgb The colour.
 * @param other Each component of the other one, 0 or 255.
 * @param percent Share of the other one.
 * @return The mixture.
 */
static long mix(long rgb, int other, int percent)
{
    long result = 0;
    int shift;

    for (shift = 16; shift >= 0; shift -= 8) {
        int x = (int)(rgb >> shift) & 0xFF;

        result |= (long)((x * (100 - percent) + other * percent) / 100) << shift;
    }
    return result;
}

/**
 * @brief How bright a colour is.
 * @param rgb The colour, or a negative value for the usual dark text.
 * @return 0 to 255.
 */
static int brightness(long rgb)
{
    if (rgb < 0) return 0;
    return (int)(((rgb >> 16 & 0xFF) * 3 + (rgb >> 8 & 0xFF) * 6 + (rgb & 0xFF)) / 10);
}

/**
 * @brief Colours of the text field that the theme does not give, from the menu.
 * @param field The look of the field.
 * @param menu The look of the menu, complete.
 */
static void complete_field(ThemeLook *field, const ThemeLook *menu)
{
    long back = menu->color[COL_BACK];

    /* the text of the menu might not be readable on the field of the screen */
    if (back == THEME_SCREEN && field->color[COL_BACK] == THEME_SCREEN) return;
    if (field->color[COL_TEXT] == THEME_SCREEN) field->color[COL_TEXT] = menu->color[COL_TEXT];
    if (field->color[COL_BACK] == THEME_SCREEN)
        field->color[COL_BACK] = brightness(field->color[COL_TEXT]) < brightness(back) ? mix(back, 255, 60)
                                                                                    : mix(back, 0, 35);
}

/**
 * @brief Black or white, whichever can be read together with a colour.
 * @param rgb The colour.
 * @return The other one.
 */
static long contrast(long rgb)
{
    return brightness(rgb) < 140 ? 0xFFFFFF : 0;
}

/**
 * @brief What the number of windows lacks, apart from the colours of its button.
 * @param t The theme.
 */
static void complete_badge(Theme *t)
{
    ThemeLook *look = &t->look[EL_BADGE];

    if (look->color[COL_TEXT] == THEME_SCREEN && look->color[COL_BACK] >= 0)
        look->color[COL_TEXT] = contrast(look->color[COL_BACK]);
    if (look->color[COL_BACK] == THEME_SCREEN && look->color[COL_TEXT] >= 0)
        look->color[COL_BACK] = contrast(look->color[COL_TEXT]);
    /* the corners of a round area need some room */
    if (look->pad_x == UNSET) look->pad_x = t->badge_round ? 2 : 1;
}

/**
 * @brief Fill in what an element lacks.
 * @param t The theme; the elements before this one are complete.
 * @param e The element.
 */
static void complete(Theme *t, int e)
{
    ThemeLook *look = &t->look[e];
    const ThemeLook *parent = parents[e] == UNSET ? NULL : &t->look[parents[e]];
    int own, i;

    if (e == EL_BADGE) complete_badge(t);
    own = look->color[COL_BACK] >= 0;
    if (own) {
        if (look->color[COL_LIGHT] == THEME_SCREEN)
            look->color[COL_LIGHT] = mix(look->color[COL_BACK], 255, 45);
        if (look->color[COL_DARK] == THEME_SCREEN)
            look->color[COL_DARK] = mix(look->color[COL_BACK], 0, 55);
    }
    /* what looks like the bar has its pattern, too; the menu has one of its own */
    if (parents[e] == EL_BAR && e != EL_MENU && t->bar_pattern[0] && look->color[COL_BACK] == THEME_SCREEN)
        look->color[COL_BACK] = THEME_NONE;
    /* the icons lie on the bar */
    if (e == EL_QUICK && look->color[COL_BACK] == THEME_SCREEN) look->color[COL_BACK] = THEME_NONE;
    /* the switcher has the pattern of the menu; how opaque that is belongs to it */
    if (e == EL_SWITCHER && !own) {
        look->color[COL_BACK] = t->menu_pattern[0] ? THEME_NONE : THEME_SCREEN;
        if (look->opacity == UNSET) look->opacity = parent->opacity;
    }
    if (look->opacity == UNSET) {
        /* the opacity comes from where the colour comes from */
        look->opacity = parent && look->color[COL_BACK] == THEME_SCREEN && e != EL_SELECTED &&
                        e != EL_ALERT && e != EL_SEARCH ? parent->opacity : 100;
    }
    if (e == EL_SEARCH) complete_field(look, parent);
    if (parent) {
        for (i = 0; i < COL_COUNT; i++) {
            if ((e == EL_SELECTED || e == EL_SEARCH) && (i == COL_BACK || i == COL_TEXT)) continue;
            /* the parent's text might not be readable on the warning colour */
            if (e == EL_ALERT && (i == COL_BACK || (i == COL_TEXT && !own))) continue;
            if (look->color[i] == THEME_SCREEN) look->color[i] = parent->color[i];
        }
    }
    if (look->frame == UNSET) look->frame = frames[e] == UNSET ? parent->frame : frames[e];
    if (look->style == UNSET) look->style = parent ? parent->style : 0;
    if (look->pad_x == UNSET) look->pad_x = parent ? parent->pad_x : t->look[EL_MENU].pad_x;
    if (!look->opacity && parent && e != EL_MENU) look->color[COL_BACK] = THEME_NONE;
}

void theme_parse(const char *text, Theme *t)
{
    ThemeLook *context = &t->look[EL_CONTEXT], *chosen = &t->look[EL_CONTEXT_SELECTED];
    int e, i, both;

    memset(t, 0, sizeof *t);
    settings_defaults(&t->suggested);
    t->bar_margin = t->bar_spacing = 2;
    t->bar_pad_y = 4;
    t->badge_visible = 1;
    t->menu_pad_y = 3;
    t->bar_icon = t->menu_icon = t->symbol_size = 16;
    for (e = 0; e < EL_COUNT; e++) {
        for (i = 0; i < COL_COUNT; i++) t->look[e].color[i] = THEME_SCREEN;
        t->look[e].frame = t->look[e].style = t->look[e].pad_x = t->look[e].opacity = UNSET;
    }
    t->marker_size = UNSET;
    read_lines(text, t);
    if (t->marker_size == UNSET) t->marker_size = t->marker == MARKER_DOT ? 4 : 2;
    if (t->marker_size < 1) t->marker_size = 1;
    if (t->look[EL_BAR].pad_x == UNSET) t->look[EL_BAR].pad_x = 6;
    both = context->color[COL_BACK] != THEME_SCREEN &&
           t->look[EL_SELECTED].color[COL_BACK] != THEME_SCREEN;
    for (e = 0; e < EL_SECTIONS; e++) complete(t, e);
    if (both) {
        *chosen = t->look[EL_SELECTED];
    } else {
        *chosen = *context;
        chosen->opacity = 100;
        chosen->color[COL_BACK] = context->color[COL_TEXT];
        chosen->color[COL_TEXT] = context->color[COL_BACK];
    }
    t->look[EL_SWITCHER_SELECTED] = t->look[EL_SELECTED];
    /* not before: an effect that is given counts more than an edge that is not */
    for (e = 0; e < EL_COUNT; e++) {
        if (t->look[e].color[COL_EFFECT] == THEME_SCREEN)
            t->look[e].color[COL_EFFECT] = t->look[e].color[COL_DARK];
    }
}

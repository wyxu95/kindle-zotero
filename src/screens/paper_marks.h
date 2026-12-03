#pragma once

#include <cairo.h>
#include <string>
#include "core/geometry.h"

namespace zk {

struct PaperMark {
    const char* hex;
    const char* color;
    const char* label;
    const char* badge;
};
inline constexpr PaperMark paperMarks[] = {
    {"#ffd400", "Yellow", "Important", "★"},
    {"#5fb236", "Green", "Definition & Theory", "i"},
    {"#ff6666", "Red", "Misunderstand", "?"},
    {"#f19837", "Orange", "Critical & Mistyping", "!"},
    {"#a28ae5", "Violet", "Reference", "“"},
    {"#aaaaaa", "Grey", "Translation", "A"},
};

int paperMark(const std::string& hex);
void drawMarkBorder(cairo_t*, Rect, int index);
void drawMarkBadge(cairo_t*, Rect, int index);
Rect paperButton(Rect bar, int index);
void drawPaperBar(cairo_t*, Rect bar, bool translating);

}  // namespace zk

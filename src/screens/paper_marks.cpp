#include "screens/paper_marks.h"

#include <algorithm>
#include <cmath>
#include "ui/paint.h"
#include "ui/theme.h"

namespace zk {
using namespace theme;

int paperMark(const std::string& hex) {
    for (int i = 0; i < 6; ++i)
        if (hex == paperMarks[i].hex) return i;
    return -1;
}

void drawMarkBorder(cairo_t* cr, Rect r, int index) {
    cairo_save(cr);
    gray(cr, 24);
    cairo_set_line_width(cr, 2);
    if (index == 1 || index == 4) {
        cairo_move_to(cr, r.x, r.y);
        for (int x = 0; x <= r.w; ++x) {
            const double dy = index == 1 ? -std::min(x % 12, 12 - x % 12) : 3 * std::sin(x * 0.32);
            cairo_line_to(cr, r.x + x, r.y + dy);
        }
        for (int x = r.w; x >= 0; --x) {
            const double dy = index == 1 ? -std::min(x % 12, 12 - x % 12) : 3 * std::sin(x * 0.32);
            cairo_line_to(cr, r.x + x, r.y + r.h - dy);
        }
        cairo_close_path(cr);
    } else {
        if (index == 0 || index == 5) {
            const double dash[] = {index == 0 ? 3.0 : 10.0, 5.0};
            cairo_set_dash(cr, dash, 2, 0);
        }
        cairo_rectangle(cr, r.x, r.y, r.w, r.h);
        if (index == 3) cairo_rectangle(cr, r.x - 4, r.y - 4, r.w + 8, r.h + 8);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
}

void drawMarkBadge(cairo_t* cr, Rect r, int index) {
    cairo_save(cr);
    gray(cr, 16);
    if (index == 0) {
        for (int i = 0; i < 10; ++i) {
            const double a = (i - 2.5) * 3.14159265 / 5, radius = r.w * (i % 2 ? 0.23 : 0.5);
            cairo_line_to(cr, r.x + r.w * 0.5 + radius * std::cos(a), r.y + r.h * 0.5 + radius * std::sin(a));
        }
        cairo_fill(cr);
    } else {
        cairo_set_line_width(cr, 2);
        cairo_rectangle(cr, r.x, r.y, r.w, r.h);
        cairo_stroke(cr);
        centredText(cr, paperMarks[index].badge, {kSans, r.h * 0.18, 700}, r);
    }
    cairo_restore(cr);
}

Rect paperButton(Rect bar, int index) {
    // Wider cells keep the two long labels legible in portrait.
    constexpr int edges[] = {0, 10, 26, 39, 55, 65, 76, 85, 94, 100};
    int left = bar.w * edges[index] / 100, right = bar.w * edges[index + 1] / 100;
    return {bar.x + left + 2, bar.y + 2, right - left - 4, bar.h - 4};
}

void drawPaperBar(cairo_t* cr, Rect bar, bool translating) {
    cairo_save(cr);
    gray(cr, 255);
    cairo_rectangle(cr, bar.x, bar.y, bar.w, bar.h);
    cairo_fill(cr);
    const double fs = std::clamp(bar.w / 260.0, 4.0, 9.0);
    const char* actions[] = {"Underline", translating ? "Working…" : "Translate", "Cancel"};
    for (int i = 0; i < 9; ++i) {
        const Rect r = paperButton(bar, i);
        gray(cr, 16);
        cairo_set_line_width(cr, 2);
        cairo_rectangle(cr, r.x, r.y, r.w, r.h);
        cairo_stroke(cr);
        if (i >= 6) {
            centredText(cr, actions[i - 6], {kSans, fs, 500}, r);
            continue;
        }
        const int badge = std::min(r.w / 5, 34);
        const int width = std::min(r.w - badge - 26, 135);
        const int x = r.x + (r.w - width - badge - 10) / 2;
        const int y = r.y + r.h / 3;
        drawMarkBadge(cr, {x, y - badge / 2, badge, badge}, i);
        Rect sample{x + badge + 10, y - r.h / 6, width, r.h / 3};
        drawMarkBorder(cr, sample, i);
        centredText(cr, paperMarks[i].color, {kSans, fs * .85, 500}, sample);
        centredText(cr, paperMarks[i].label, {kSans, fs, 500}, {r.x, r.y + r.h / 2, r.w, r.h / 2});
    }
    cairo_restore(cr);
}
}  // namespace zk

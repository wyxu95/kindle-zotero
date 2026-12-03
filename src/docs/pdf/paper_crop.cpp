// Paper cropping adapted from kindle-zotero's pdf-engine. All measurements are
// in MuPDF page space, so fit() also applies the crop to selection and annotations.
#include "docs/pdf/pdf_engine.h"
extern "C" {
#include <mupdf/fitz.h>
}
#include <algorithm>
#include <cmath>

namespace zk {
namespace {

float width(fz_rect r) { return r.x1 - r.x0; }
float height(fz_rect r) { return r.y1 - r.y0; }
bool full(fz_rect ink, fz_rect page) {
    return width(ink) >= .96f * width(page) && height(ink) >= .96f * height(page);
}

// Split text lines at large gaps so a line number or a margin stamp cannot set
// the width of a column. Use the outer percentiles of dense body lines.
fz_rect measure(fz_rect page, fz_stext_page* text, fz_pixmap* pix) {
    const float w = width(page), h = height(page);
    std::vector<fz_rect> spans;
    std::vector<float> left, right;
    auto add = [&](fz_rect r) {
        if (fz_is_empty_rect(r)) return;
        spans.push_back(r);
        const float y = ((r.y0 + r.y1) / 2 - page.y0) / h;
        if (y >= .08f && y <= .92f && width(r) >= .18f * w) {
            left.push_back(r.x0);
            right.push_back(r.x1);
        }
    };
    for (auto* block = text->first_block; block; block = block->next) {
        if (block->type != FZ_STEXT_BLOCK_TEXT) continue;
        for (auto* line = block->u.t.first_line; line; line = line->next) {
            fz_rect span = fz_empty_rect;
            for (auto* ch = line->first_char; ch; ch = ch->next) {
                if (ch->c <= 32) continue;
                const auto r = fz_rect_from_quad(ch->quad);
                if (!fz_is_empty_rect(span) && r.x0 - span.x1 > .015f * w) {
                    add(span);
                    span = fz_empty_rect;
                }
                span = fz_union_rect(span, r);
            }
            add(span);
        }
    }

    // Count ink in a small gray rendering to include diagrams, rules and scans,
    // including PDFs whose declared bounding box is a white page background.
    const int nx = pix->w, ny = pix->h;
    std::vector<int> columns(nx);
    for (int y = ny / 100; y < ny - ny / 100; ++y)
        for (int x = nx / 100; x < nx - nx / 100; ++x)
            if (pix->samples[y * pix->stride + x] < 238) ++columns[x];
    float l = page.x1, r = page.x0;
    for (int x = 0; x < nx; ++x) {
        if (columns[x] < std::max(2, ny / 220)) continue;
        l = std::min(l, page.x0 + w * x / nx);
        r = std::max(r, page.x0 + w * (x + 1) / nx);
    }
    if (left.size() >= 4) {
        std::sort(left.begin(), left.end());
        std::sort(right.begin(), right.end());
        const auto skip = std::lround(.05 * (left.size() - 1));
        const float a = left[skip], b = right[right.size() - 1 - skip];
        if (l < page.x0 + .05f * w) l = a;
        if (r > page.x1 - .05f * w) r = b;
        l = std::min(l, a);
        r = std::max(r, b);
        for (auto s : spans) {
            if (width(s) <= .08f * w && (s.x0 < page.x0 + .1f*w || s.x1 > page.x1 - .1f*w)) continue;
            if (s.x0 >= a - .06f*w && s.x1 <= b + .06f*w) {
                l = std::min(l, s.x0);
                r = std::max(r, s.x1);
            }
        }
    }
    // Preserve wide figures even when a narrow stamp occupies the outer edge.
    for (int y = 0; y < ny; ++y) {
        int start = -1, last = -1;
        for (int x = 0; x < nx; ++x) {
            if (pix->samples[y * pix->stride + x] >= 238) continue;
            if (start < 0 || x - last > nx / 25) start = x;
            last = x;
            if (x - start >= nx / 4) {
                l = std::min(l, page.x0 + w * start / nx);
                r = std::max(r, page.x0 + w * (x + 1) / nx);
            }
        }
    }
    if (r <= l) return fz_empty_rect;
    float top = page.y1, bottom = page.y0;
    for (auto s : spans) {
        if (s.x1 < l - 15 || s.x0 > r + 15) continue;
        top = std::min(top, s.y0);
        bottom = std::max(bottom, s.y1);
    }
    const int first = std::max(0, int((l - 15 - page.x0) * nx / w));
    const int end = std::min(nx, int(std::ceil((r + 15 - page.x0) * nx / w)));
    for (int y = 0; y < ny; ++y) {
        const auto* row = pix->samples + y * pix->stride;
        if (std::count_if(row + first, row + end, [](int v) { return v < 238; }) < 2) continue;
        top = std::min(top, page.y0 + h * y / ny);
        bottom = std::max(bottom, page.y0 + h * (y + 1) / ny);
    }
    return fz_intersect_rect(page, {l, top, r, bottom});
}

}  // namespace

const PdfEngine::PaperPage& PdfEngine::measurePaper(int index) {
    auto [it, fresh] = paperPages_.try_emplace(index);
    if (!fresh) return it->second;
    fz_page* page = nullptr;
    fz_stext_page* text = nullptr;
    fz_pixmap* pix = nullptr;
    fz_var(page);
    fz_var(text);
    fz_var(pix);
    fz_try(ctx_) {
        page = fz_load_page(ctx_, doc_, index);
        const auto bounds = fz_bound_page(ctx_, page);
        if (width(bounds) >= 50 && height(bounds) >= 50) {
            const float scale = std::min(240.f / width(bounds), 512.f / height(bounds));
            text = fz_new_stext_page_from_page(ctx_, page, nullptr);
            pix = fz_new_pixmap_from_page(ctx_, page, fz_scale(scale, scale), fz_device_gray(ctx_), 0);
            const auto ink = measure(bounds, text, pix);
            if (!fz_is_empty_rect(ink) && !full(ink, bounds))
                it->second = {width(bounds), height(bounds), ink.x0 - bounds.x0, ink.y0 - bounds.y0,
                              ink.x1 - bounds.x0, ink.y1 - bounds.y0};
        }
    }
    fz_always(ctx_) {
        fz_drop_pixmap(ctx_, pix);
        fz_drop_stext_page(ctx_, text);
        fz_drop_page(ctx_, page);
    }
    fz_catch(ctx_) { return it->second; }
    return it->second;
}

bool PdfEngine::paperCrop(int page, float box[4]) {
    if (paperSamples_.empty()) {
        const int n = pdfPages();
        for (int i = 0; i < std::min(n, n <= 8 ? n : 4); ++i) paperSamples_.push_back(i);
        if (n > 8)
            for (int i = 1; i <= 4; ++i) paperSamples_.push_back((n - 1) * i / 5);
    }
    const auto& current = measurePaper(page);
    if (!current.w) return false;
    fz_rect sides[] = {fz_empty_rect, fz_empty_rect};
    for (int i : paperSamples_) {
        const auto& p = measurePaper(i);
        if (std::round(p.w / 2) != std::round(current.w / 2) ||
            std::round(p.h / 2) != std::round(current.h / 2)) continue;
        sides[i % 2] = fz_union_rect(sides[i % 2], {p.l, p.t, p.r, p.b});
    }
    // Mirrored pages have independent centres and a common scale. Always
    // include the current page, even if its widest figure was outside the sample.
    auto ink = fz_union_rect(sides[page % 2], {current.l, current.t, current.r, current.b});
    const auto other = sides[1 - page % 2];
    const float w = std::min(current.w, std::max(width(ink), width(other)) + 32);
    const float h = std::min(current.h, std::max(height(ink), height(other)) + 32);
    if (w < .45f * current.w || h < .45f * current.h) return false;
    box[0] = std::clamp((ink.x0 + ink.x1 - w) / 2, 0.f, current.w - w);
    box[1] = std::clamp((ink.y0 + ink.y1 - h) / 2, 0.f, current.h - h);
    box[2] = box[0] + w;
    box[3] = box[1] + h;
    return true;
}

}  // namespace zk

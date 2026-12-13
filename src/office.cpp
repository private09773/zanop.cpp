// zanop::office implementation - document model for Office Suite apps.
#include "zanop/office.hpp"

namespace zanop {
namespace office {

namespace {

usize slen(const char* s) {
    usize n = 0;
    while (s[n]) ++n;
    return n;
}

// Copy at most cap-1 chars, NUL-terminate, return copied count.
usize scopy(char* dst, const char* src, usize cap) {
    usize n = 0;
    while (src[n] && n + 1 < cap) { dst[n] = src[n]; ++n; }
    dst[n] = '\0';
    return n;
}

bool is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c < 0; // UTF-8 lead bytes
}

} // namespace

// ---------------------------------------------------------------------------
// Document
// ---------------------------------------------------------------------------

void Document::clear() {
    for (usize i = 0; i < DOC_MAX_LINES; ++i) lines_[i][0] = '\0';
    count_ = 1;
}

const char* Document::line(usize index) const {
    if (index >= count_) return "";
    return lines_[index];
}

bool Document::set_line(usize index, const char* text) {
    if (index >= count_) return false;
    scopy(lines_[index], text, DOC_LINE_MAX);
    return true;
}

bool Document::insert_line(usize index, const char* text) {
    if (count_ >= DOC_MAX_LINES || index > count_) return false;
    for (usize i = count_; i > index; --i) {
        scopy(lines_[i], lines_[i - 1], DOC_LINE_MAX);
    }
    ++count_;
    return set_line(index, text);
}

bool Document::remove_line(usize index) {
    if (index >= count_ || count_ == 1) return false;
    for (usize i = index; i + 1 < count_; ++i) {
        scopy(lines_[i], lines_[i + 1], DOC_LINE_MAX);
    }
    --count_;
    lines_[count_][0] = '\0';
    return true;
}

bool Document::insert_text(usize line, usize col, const char* text) {
    if (line >= count_) return false;
    char* dst = lines_[line];
    const usize len = slen(dst);
    const usize tlen = slen(text);
    if (col > len) col = len;
    if (len + tlen + 1 > DOC_LINE_MAX) return false; // would overflow

    // shift tail right
    for (usize i = len; i > col; --i) dst[i + tlen - 1] = dst[i - 1];
    for (usize i = 0; i < tlen; ++i) dst[col + i] = text[i];
    dst[len + tlen] = '\0';
    return true;
}

bool Document::delete_chars(usize line, usize col, usize count) {
    if (line >= count_) return false;
    char* dst = lines_[line];
    const usize len = slen(dst);
    if (col > len) col = len;
    if (col + count > len) count = len - col;
    for (usize i = col; dst[i]; ++i) dst[i] = dst[i + count];
    return true;
}

bool Document::split_line(usize line, usize col) {
    if (line >= count_ || count_ >= DOC_MAX_LINES) return false;
    char* src = lines_[line];
    const usize len = slen(src);
    if (col > len) col = len;

    // tail -> buffer of the new line
    char tail[DOC_LINE_MAX];
    scopy(tail, src + col, DOC_LINE_MAX);
    src[col] = '\0';

    // insert an empty line below and fill it
    if (!insert_line(line + 1, "")) return false;
    return set_line(line + 1, tail);
}

bool Document::join_line(usize line) {
    if (line + 1 >= count_) return false;      // nothing below to join
    char* dst = lines_[line];
    const usize len = slen(dst);
    const usize nlen = slen(lines_[line + 1]);
    if (len + nlen + 1 > DOC_LINE_MAX) return false;

    scopy(dst + len, lines_[line + 1], DOC_LINE_MAX - len);
    return remove_line(line + 1);
}

i64 Document::find(const char* needle, usize from_line) const {
    if (!needle[0]) return -1;
    const usize nlen = slen(needle);
    for (usize i = from_line; i < count_; ++i) {
        const char* l = lines_[i];
        for (usize j = 0; l[j]; ++j) {
            usize k = 0;
            while (k < nlen && l[j + k] == needle[k]) ++k;
            if (k == nlen) return static_cast<i64>(i);
        }
    }
    return -1;
}

usize Document::replace_all(const char* needle, const char* replacement) {
    if (!needle[0]) return 0;
    const usize nlen = slen(needle);
    const usize rlen = slen(replacement);
    usize hits = 0;
    for (usize i = 0; i < count_; ++i) {
        // Single left-to-right pass over a snapshot of the line; the
        // replacement text itself is never rescanned.
        char src[DOC_LINE_MAX];
        scopy(src, lines_[i], DOC_LINE_MAX);
        usize w = 0, j = 0;
        bool replaced = false;
        while (src[j] && w + 1 < DOC_LINE_MAX) {
            usize k = 0;
            while (k < nlen && src[j + k] == needle[k]) ++k;
            if (k == nlen && w + rlen < DOC_LINE_MAX) {
                for (usize t = 0; t < rlen; ++t) lines_[i][w++] = replacement[t];
                j += nlen;
                replaced = true;
                ++hits;
            } else {
                lines_[i][w++] = src[j++];
            }
        }
        lines_[i][w] = '\0';
        (void)replaced;
    }
    return hits;
}

usize Document::char_count() const {
    usize n = 0;
    for (usize i = 0; i < count_; ++i) n += slen(lines_[i]);
    return n;
}

usize Document::word_count() const {
    usize words = 0;
    for (usize i = 0; i < count_; ++i) {
        const char* l = lines_[i];
        bool in_word = false;
        for (usize j = 0; l[j]; ++j) {
            if (is_word_char(l[j])) {
                if (!in_word) ++words;
                in_word = true;
            } else {
                in_word = false;
            }
        }
    }
    return words;
}

bool Document::load(const char* path) {
    clear();
    char buf[DOC_LINE_MAX];
    u64 nread = 0;
    if (!fs::read_file(path, buf, sizeof buf - 1, &nread)) return false;
    buf[nread] = '\0';

    // Split on '\n', respecting DOC_MAX_LINES. count_ is set directly:
    // set_line() cannot grow beyond the current line count.
    usize start = 0;
    usize line_index = 0;
    for (usize i = 0; i <= nread && line_index < DOC_MAX_LINES; ++i) {
        if (i == nread || buf[i] == '\n') {
            if (i == nread && start == i) break; // no trailing empty line
            buf[i] = '\0';                       // safe: i <= nread
            scopy(lines_[line_index], buf + start, DOC_LINE_MAX);
            ++line_index;
            start = i + 1;
        }
    }
    count_ = line_index ? line_index : 1;
    return true;
}

bool Document::save(const char* path) const {
    // Two-pass: build in memory chunks small enough for fs::write_file
    // by writing the first line then appending the rest.
    if (count_ == 1 && lines_[0][0] == '\0') {
        return fs::write_file(path, "", 0);
    }
    bool first = true;
    for (usize i = 0; i < count_; ++i) {
        char chunk[DOC_LINE_MAX + 1];
        usize n = scopy(chunk, lines_[i], DOC_LINE_MAX);
        chunk[n] = '\n';
        if (first) {
            if (!fs::write_file(path, chunk, n + 1)) return false;
            first = false;
        } else {
            if (!fs::append_file(path, chunk, n + 1)) return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Clipboard
// ---------------------------------------------------------------------------

namespace {
char g_clipboard[CLIP_MAX];
bool g_clipboard_set = false;
} // namespace

bool set_clipboard(const char* text) {
    scopy(g_clipboard, text, CLIP_MAX);
    g_clipboard_set = true;
    return true;
}

const char* clipboard() {
    return g_clipboard_set ? g_clipboard : "";
}

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------

usize text_width(const char* text) {
    return slen(text); // 1 cell per codepoint in the GUI fixed font
}

} // namespace office
} // namespace zanop

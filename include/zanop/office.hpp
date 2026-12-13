/// zanop::office - document model for Office Suite style apps.
//
// Provides the pieces a word processor / editor needs on top of the
// SDK: a fixed-capacity line document, text insertion and deletion,
// line split/join (Enter/Backspace editing), search and replace,
// clipboard, document statistics and load/save through the fs API.
//
// Like the rest of the SDK there is no heap allocation and no STL in
// the public API: a Document owns one fixed block of line buffers,
// which makes it safe for even the most minimal ZDOS apps.
#pragma once

#include "types.hpp"
#include "fs.hpp"

namespace zanop {
namespace office {

// Capacity limits of the document model.
constexpr usize DOC_MAX_LINES = 256;  // lines per document
constexpr usize DOC_LINE_MAX  = 120;  // chars per line, incl. NUL
constexpr usize CLIP_MAX      = 256;  // clipboard size, incl. NUL

// Text style runs, enough for bold/italic/underline decoration in a
// simple word processor. Ranges are [start, start+len) within a line.
enum class Style : u8 {
    Plain = 0,
    Bold = 1 << 0,
    Italic = 1 << 1,
    Underline = 1 << 2,
};

struct Span {
    u16 start = 0;
    u16 len = 0;
    u8 style = 0; // bitwise-or of Style values
};

// ---------------------------------------------------------------------------
// Document - an editable multi-line text buffer
// ---------------------------------------------------------------------------

class Document {
public:
    Document() { clear(); }

    // Reset to one empty line.
    void clear();

    usize line_count() const { return count_; }
    const char* line(usize index) const;           // "" when out of range
    bool set_line(usize index, const char* text);  // replace a whole line
    bool insert_line(usize index, const char* text); // shift down, insert
    bool remove_line(usize index);

    // Character-level editing. col counts characters from line start.
    bool insert_text(usize line, usize col, const char* text);
    bool delete_chars(usize line, usize col, usize count);

    // Enter / Backspace editing primitives.
    bool split_line(usize line, usize col);  // text after col moves down
    bool join_line(usize line);              // line+1 appended to line

    // Search: returns the line index of the first hit at or after
    // from_line, or -1. replace_all returns the number of replacements.
    i64 find(const char* needle, usize from_line = 0) const;
    usize replace_all(const char* needle, const char* replacement);

    // Statistics.
    usize char_count() const;   // excluding newlines
    usize word_count() const;

    // Persistence through zanop::fs. load() replaces the content;
    // save() truncates then writes one line per row.
    bool load(const char* path);
    bool save(const char* path) const;

private:
    char lines_[DOC_MAX_LINES][DOC_LINE_MAX];
    usize count_ = 1;
};

// ---------------------------------------------------------------------------
// Clipboard (per-process, like real office suites' kill ring start)
// ---------------------------------------------------------------------------

bool set_clipboard(const char* text);
const char* clipboard();

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------

// Approximate rendered width of text in the GUI's fixed font.
usize text_width(const char* text);

} // namespace office
} // namespace zanop

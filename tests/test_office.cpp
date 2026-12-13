// test_office.cpp - functional checks for zanop::office (host build).
#include <zanop/office.hpp>
#include <cstdio>

using namespace zanop;
using namespace zanop::office;

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++fails; } } while (0)

int main() {
    Document d;
    CHECK(d.line_count() == 1);
    d.set_line(0, "hello teh world");
    CHECK(d.char_count() == 15);
    CHECK(d.word_count() == 3);

    // insert
    CHECK(d.insert_text(0, 5, " there"));
    CHECK(d.line(0)[5] == ' ' );

    // split / join
    d.clear(); d.set_line(0, "abcdef");
    CHECK(d.split_line(0, 3));
    CHECK(d.line_count() == 2);
    CHECK(d.line(0)[0] == 'a' && d.line(0)[3] == '\0');
    CHECK(d.line(1)[0] == 'd');
    CHECK(d.join_line(0));
    CHECK(d.line_count() == 1);
    CHECK(d.line(0)[0] == 'a' && d.line(0)[3] == 'd');  // "abcdef"

    // delete / backspace join behaviour
    CHECK(d.delete_chars(0, 0, 1)); // "bcdef"
    CHECK(d.line(0)[0] == 'b');

    // find / replace
    d.clear(); d.set_line(0, "the teh teh end");
    CHECK(d.find("teh") == 0);
    CHECK(d.find("missing") == -1);
    CHECK(d.find("teh", 1) == -1); // single-line doc: nothing at/after 1
    usize n = d.replace_all("teh", "the");
    CHECK(n == 2);
    // "the the the end"
    CHECK(d.word_count() == 4);
    CHECK(d.line(0)[4] == 't' && d.line(0)[5] == 'h' && d.line(0)[6] == 'e');

    // replace with longer string
    d.clear(); d.set_line(0, "a b a");
    n = d.replace_all("a", "aa");
    CHECK(n == 2);
    CHECK(d.char_count() == 7);  // "aa b aa"

    // clipboard
    set_clipboard("clip");
    CHECK(clipboard()[0] == 'c' && clipboard()[3] == 'p' && clipboard()[4] == '\0');

    // insert_line / remove_line
    d.clear();
    d.set_line(0, "one");
    CHECK(d.insert_line(1, "two"));
    CHECK(d.insert_line(2, "three"));
    CHECK(d.line_count() == 3);
    CHECK(d.line(2)[0] == 't' && d.line(2)[2] == 'r');
    CHECK(d.remove_line(1));
    CHECK(d.line_count() == 2);
    CHECK(d.line(1)[0] == 't' && d.line(1)[2] == 'r'); // "three"

    // save + load round trip
    d.clear();
    d.set_line(0, "alpha beta");
    d.insert_line(1, "gamma line");
    CHECK(d.save("/tmp/zoffice_test.txt"));
    Document d2;
    CHECK(d2.load("/tmp/zoffice_test.txt"));
    CHECK(d2.line_count() == 2);
    CHECK(d2.line(0)[0] == 'a');
    CHECK(d2.line(1)[0] == 'g');
    CHECK(d2.char_count() == d.char_count());

    if (fails == 0) printf("OFFICE TESTS: ALL PASS\n");
    return fails;
}

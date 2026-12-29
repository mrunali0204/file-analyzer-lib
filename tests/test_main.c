#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_info.h"

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static FileStats stat_of(const char *text, size_t n)
{
    FileStats s;
    CHECK(analyzeBuffer((const unsigned char *)text, n, &s) == FA_OK);
    return s;
}
#define S(t) stat_of(t, sizeof(t) - 1)

static void save(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f) { fputs(text, f); fclose(f); }
}

int main(void)
{
    FileStats s;
    CompareResult r;
    char *big;
    size_t n = 1000000;

    s = S("");                  CHECK(s.bytes == 0 && s.lines == 0 && s.words == 0);
    s = S("one line\n");        CHECK(s.lines == 1 && s.words == 2);
    s = S("a\nbb\nccc\n");      CHECK(s.lines == 3 && s.longest_line == 3 && s.shortest_line == 1);
    s = S("a\nb");              CHECK(s.lines == 2);
    s = S("a    b");            CHECK(s.words == 2 && s.whitespace == 4);
    s = S("a\tb\r\nc");         CHECK(s.words == 3 && s.whitespace == 3);
    s = S("a\0b");              CHECK(s.is_binary && s.bytes == 3);
    s = S("go go go");          CHECK(s.words == 3 && s.average_word_length == 2.0);
    s = S("Hi, there!");        CHECK(s.special == 2 && s.alphabets == 7);

    big = malloc(n);
    CHECK(big != NULL);
    if (big) {
        memset(big, 'x', n);
        s = stat_of(big, n);    CHECK(s.bytes == n && s.words == 1);
        free(big);
    }

    CHECK(analyzeFile("no_such_file", &s) == FA_ERR_OPEN);
    save("t1.tmp", "abc"); save("t2.tmp", "abd");
    CHECK(compareFiles("t1.tmp", "t1.tmp", &r) == FA_OK && r.identical);
    CHECK(compareFiles("t1.tmp", "t2.tmp", &r) == FA_OK && !r.identical && r.first_difference == 2);
    remove("t1.tmp"); remove("t2.tmp");

    printf(failures ? "%d test(s) failed\n" : "All tests passed\n", failures);
    return failures != 0;
}

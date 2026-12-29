/* Browser bridge: all analysis is done by the C library. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "report.h"
#include "text_analysis.h"

/* Turns what was written to a temp file into a string that JS must free. */
static char *slurp(FILE *f)
{
    long n = ftell(f);
    char *s = n < 0 ? NULL : malloc((size_t)n + 1);
    if (s) {
        rewind(f);
        s[fread(s, 1, (size_t)n, f)] = '\0';
    }
    fclose(f);
    return s;
}

/* format: 0 = text, 1 = CSV, 2 = JSON */
EMSCRIPTEN_KEEPALIVE
char *fa_report(const unsigned char *data, int size, const char *name, int format)
{
    FileStats s;
    FILE *f;
    FaStatus st;
    if (size < 0 || analyzeBuffer(data, (size_t)size, &s) != FA_OK) return NULL;
    f = tmpfile();
    if (!f) return NULL;
    if (format == 2) st = generateJSONReport(f, name, &s);
    else if (format == 1) st = generateCSVReport(f, name, &s);
    else st = generateTextReport(f, name, &s);
    if (st != FA_OK) { fclose(f); return NULL; }
    return slurp(f);
}

static int isStop(const char *w)
{
    static const char *const stop =
        " a about after all also am an and any are as at be because been but by can could "
        "did do does for from had has have he her his how i if in into is it its just me "
        "more my no not of on one or our out she so some than that the their them then "
        "there these they this to up us was we were what when where which who will with "
        "would you your ";
    char key[24];
    if (strlen(w) > 20) return 0;
    snprintf(key, sizeof key, " %s ", w);
    return strstr(stop, key) != NULL;
}

static int isDigitByte(unsigned char c) { return c >= '0' && c <= '9'; }
static int isAlnumByte(unsigned char c) { return isDigitByte(c) || ((c | 32) >= 'a' && (c | 32) <= 'z'); }
static int isSpaceByte(unsigned char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

/* Paragraphs, sentences, questions, exclamations, numbers and their sum. */
static void writeProse(FILE *f, const unsigned char *d, size_t n)
{
    size_t i, paragraphs = 0, sentences = 0, questions = 0, exclaims = 0, numbers = 0;
    int lineHasText = 0, inParagraph = 0, open = 0, q = 0, e = 0;
    double sum = 0;

    for (i = 0; i < n; i++) {
        unsigned char c = d[i];
        if (c == '\n') {
            if (!lineHasText) inParagraph = 0;
            lineHasText = 0;
        } else if (!isSpaceByte(c)) {
            if (!inParagraph) { paragraphs++; inParagraph = 1; }
            lineHasText = 1;
        }
        if (isAlnumByte(c) || c >= 0x80) open = 1;
        if (c == '.' || c == '!' || c == '?') {
            q |= c == '?';
            e |= c == '!';
            /* "3.14" does not end a sentence: require a gap afterwards. */
            if (open && (i + 1 == n || isSpaceByte(d[i + 1]) || d[i + 1] == '"')) {
                sentences++; questions += q; exclaims += e;
                open = q = e = 0;
            }
        } else if (!isSpaceByte(c) && c != '"') q = e = 0;
    }
    if (open) sentences++;

    for (i = 0; i < n; i++) {
        double value = 0, scale = 1;
        if (!isDigitByte(d[i]) || (i && isAlnumByte(d[i - 1]))) continue;
        for (; i < n; i++) {
            if (isDigitByte(d[i])) value = value * 10 + (d[i] - '0');
            else if (!(d[i] == ',' && i + 3 < n && isDigitByte(d[i + 1]) &&
                       isDigitByte(d[i + 2]) && isDigitByte(d[i + 3]))) break;
        }
        if (i + 1 < n && d[i] == '.' && isDigitByte(d[i + 1]))
            for (i++; i < n && isDigitByte(d[i]); i++)
                value += (d[i] - '0') * (scale /= 10);
        numbers++;
        sum += value;
        i--;
    }
    if (!(sum < 1e300)) sum = 1e300; /* keeps the JSON valid */
    fprintf(f, "\"paragraphs\":%zu,\"sentences\":%zu,\"questions\":%zu,"
            "\"exclamations\":%zu,\"numbers\":%zu,\"sum\":%.15g,",
            paragraphs, sentences, questions, exclaims, numbers, sum);
}

/* Everything the dashboard needs beyond the basic report, as JSON. */
EMSCRIPTEN_KEEPALIVE
char *fa_details(const unsigned char *data, int size)
{
    WordList w;
    size_t counts[FA_CHAR_RANGE], lengths[12] = {0}, i, n, function = 0;
    FILE *f;
    if (size < 0 || getWordFrequency(data, (size_t)size, &w) != FA_OK) return NULL;
    f = tmpfile();
    if (!f) { freeWordList(&w); return NULL; }
    fprintf(f, "{\"type\":\"%s\",", detectFileType(data, (size_t)size));
    writeProse(f, data, (size_t)size);

    fputs("\"words\":[", f);
    for (i = 0, n = 0; i < w.size; i++) {
        size_t len = strlen(w.items[i].word);
        lengths[len > 12 ? 11 : len - 1] += w.items[i].count;
        if (isStop(w.items[i].word)) function += w.items[i].count;
        else if (n < 12)
            fprintf(f, "%s[\"%s\",%zu]", n++ ? "," : "", w.items[i].word, w.items[i].count);
    }
    fprintf(f, "],\"content\":%zu,\"function\":%zu,\"lengths\":[", w.total - function, function);
    for (i = 0; i < 12; i++) fprintf(f, "%s%zu", i ? "," : "", lengths[i]);
    fputs("],\"chars\":[", f);
    getCharacterFrequency(data, (size_t)size, counts);
    for (n = 0; n < 10; n++) {
        size_t best = 0;
        for (i = 33; i < 127; i++)
            if (counts[i] > counts[best]) best = i;
        if (best == 0 || !counts[best]) break;
        fprintf(f, "%s[\"%s%c\",%zu]", n ? "," : "",
                (best == '"' || best == '\\') ? "\\" : "", (int)best, counts[best]);
        counts[best] = 0;
    }
    fputs("]}", f);
    freeWordList(&w);
    return slurp(f);
}

/* Returns -1 if identical, otherwise the offset of the first difference. */
EMSCRIPTEN_KEEPALIVE
int fa_compare(const unsigned char *a, int na, const unsigned char *b, int nb)
{
    int i = 0, n = na < nb ? na : nb;
    while (i < n && a[i] == b[i]) i++;
    return (i == n && na == nb) ? -1 : i;
}

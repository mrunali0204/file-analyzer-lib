#include "report.h"

/* File names that are not plain ASCII get '?' so output stays valid UTF-8. */
static void writeName(FILE *out, const char *s, int json)
{
    fputc('"', out);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 0x80) fputc('?', out);
        else if (json && (c == '"' || c == '\\')) fprintf(out, "\\%c", c);
        else if (json && c < 32) fprintf(out, "\\u%04x", c);
        else if (c == '"') fputs("\"\"", out);
        else fputc(c, out);
    }
    fputc('"', out);
}

FaStatus generateTextReport(FILE *out, const char *name, const FileStats *s)
{
    if (!out || !name || !s) return FA_ERR_ARG;
    fprintf(out, "File: %s (%s)\n", name, s->is_binary ? "binary" : "text");
    fprintf(out, "Bytes: %zu\nUTF-8 code points: %zu\n", s->bytes, s->code_points);
    fprintf(out, "Lines: %zu\nWords: %zu\n", s->lines, s->words);
    fprintf(out, "Letters: %zu\nDigits: %zu\n", s->alphabets, s->digits);
    fprintf(out, "Whitespace: %zu\nSpecial: %zu\n", s->whitespace, s->special);
    fprintf(out, "Longest line: %zu\nShortest line: %zu\n", s->longest_line, s->shortest_line);
    fprintf(out, "Average word length: %.2f\n", s->average_word_length);
    return ferror(out) ? FA_ERR_WRITE : FA_OK;
}

FaStatus generateCSVReport(FILE *out, const char *name, const FileStats *s)
{
    if (!out || !name || !s) return FA_ERR_ARG;
    fputs("file,bytes,code_points,lines,words,letters,digits,whitespace,special,"
          "longest_line,shortest_line,average_word_length,binary\n", out);
    writeName(out, name, 0);
    fprintf(out, ",%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%.2f,%d\n",
            s->bytes, s->code_points, s->lines, s->words, s->alphabets, s->digits,
            s->whitespace, s->special, s->longest_line, s->shortest_line,
            s->average_word_length, s->is_binary);
    return ferror(out) ? FA_ERR_WRITE : FA_OK;
}

FaStatus generateJSONReport(FILE *out, const char *name, const FileStats *s)
{
    if (!out || !name || !s) return FA_ERR_ARG;
    fputs("{\"file\":", out);
    writeName(out, name, 1);
    fprintf(out, ",\"bytes\":%zu,\"code_points\":%zu,\"lines\":%zu,\"words\":%zu,"
            "\"letters\":%zu,\"digits\":%zu,\"whitespace\":%zu,\"special\":%zu,",
            s->bytes, s->code_points, s->lines, s->words, s->alphabets,
            s->digits, s->whitespace, s->special);
    fprintf(out, "\"longest_line\":%zu,\"shortest_line\":%zu,"
            "\"average_word_length\":%.2f,\"binary\":%s}\n",
            s->longest_line, s->shortest_line, s->average_word_length,
            s->is_binary ? "true" : "false");
    return ferror(out) ? FA_ERR_WRITE : FA_OK;
}


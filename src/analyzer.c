// // header files
// #include <stdio.h>
// #include "analyzer.h"

// // function definition

// long int countCharacters(FILE *fp)
// {
//     int ch;
//     long int charCount = 0;

//     rewind(fp);

//     while((ch = fgetc(fp)) != EOF)
//     {
//         charCount++;
//     }

//     return charCount;
// }


#include "analyzer.h"
#include "text_analysis.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int isSpace(unsigned char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

const char *faStatusMessage(FaStatus status)
{
    switch (status) {
    case FA_OK:         return "success";
    case FA_ERR_ARG:    return "invalid argument";
    case FA_ERR_OPEN:   return "cannot open file";
    case FA_ERR_READ:   return "error reading file";
    case FA_ERR_MEMORY: return "out of memory";
    case FA_ERR_WRITE:  return "error writing output";
    }
    return "unknown error";
}

/* Reads in chunks and doubles the buffer, so it never relies on ftell(). */
FaStatus faReadFile(const char *path, unsigned char **data, size_t *size)
{
    FILE *file;
    unsigned char *buffer = NULL, *grown;
    size_t used = 0, capacity = 0, got;
    FaStatus status = FA_OK;

    if (!path || !data || !size) return FA_ERR_ARG;
    *data = NULL;
    *size = 0;
    file = fopen(path, "rb");
    if (!file) return FA_ERR_OPEN;

    do {
        if (used == capacity) {
            if (capacity > SIZE_MAX / 2) { status = FA_ERR_MEMORY; break; }
            capacity = capacity ? capacity * 2 : 4096;
            grown = realloc(buffer, capacity);
            if (!grown) { status = FA_ERR_MEMORY; break; }
            buffer = grown;
        }
        got = fread(buffer + used, 1, capacity - used, file);
        used += got;
    } while (got > 0);

    if (status == FA_OK && ferror(file)) status = FA_ERR_READ;
    fclose(file);
    if (status != FA_OK) { free(buffer); return status; }
    *data = buffer;
    *size = used;
    return FA_OK;
}

size_t countCharacters(const unsigned char *data, size_t size)
{
    return data ? size : 0;
}

size_t countCodePoints(const unsigned char *data, size_t size)
{
    size_t i, n = 0;
    if (!data) return 0;
    for (i = 0; i < size; i++)
        if ((data[i] & 0xC0) != 0x80) n++;
    return n;
}

size_t countLines(const unsigned char *data, size_t size)
{
    size_t i, n = 0;
    if (!data || size == 0) return 0;
    for (i = 0; i < size; i++)
        if (data[i] == '\n') n++;
    return n + (data[size - 1] != '\n');
}

size_t countWords(const unsigned char *data, size_t size)
{
    size_t i, n = 0;
    int inside = 0;
    if (!data) return 0;
    for (i = 0; i < size; i++) {
        if (isSpace(data[i])) inside = 0;
        else if (!inside) { inside = 1; n++; }
    }
    return n;
}

FaStatus getFileSize(const char *path, size_t *size)
{
    unsigned char chunk[4096];
    size_t got, total = 0;
    FILE *file;
    int failed;

    if (!path || !size) return FA_ERR_ARG;
    file = fopen(path, "rb");
    if (!file) return FA_ERR_OPEN;
    while ((got = fread(chunk, 1, sizeof chunk, file)) > 0) total += got;
    failed = ferror(file);
    fclose(file);
    if (failed) return FA_ERR_READ;
    *size = total;
    return FA_OK;
}

const char *detectFileType(const unsigned char *data, size_t size)
{
    size_t i, sample, control = 0;
    if (!data || size == 0) return "empty";
    if (size >= 5 && !memcmp(data, "%PDF-", 5)) return "pdf";
    if (size >= 8 && !memcmp(data, "\x89PNG\r\n\x1a\n", 8)) return "png";
    if (size >= 3 && !memcmp(data, "\xFF\xD8\xFF", 3)) return "jpeg";
    if (size >= 4 && !memcmp(data, "PK\x03\x04", 4)) return "zip";

    /* Heuristic: a NUL byte or over 10% control bytes means binary. */
    sample = size < 8000 ? size : 8000;
    for (i = 0; i < sample; i++) {
        if (data[i] == 0) return "binary";
        if (data[i] < 32 && !isSpace(data[i])) control++;
    }
    return control > sample / 10 ? "binary" : "text";
}

FaStatus analyzeBuffer(const unsigned char *data, size_t size, FileStats *s)
{
    WordList words;
    FaStatus status;
    const char *type;

    if (!s || (!data && size > 0)) return FA_ERR_ARG;
    memset(s, 0, sizeof *s);
    status = getWordFrequency(data, size, &words);
    if (status != FA_OK) return status;

    s->bytes = countCharacters(data, size);
    s->code_points = countCodePoints(data, size);
    s->lines = countLines(data, size);
    s->words = countWords(data, size);
    s->alphabets = countAlphabets(data, size);
    s->digits = countDigits(data, size);
    s->whitespace = countWhitespace(data, size);
    s->special = countSpecialCharacters(data, size);
    s->longest_line = getLongestLine(data, size);
    s->shortest_line = getShortestLine(data, size);
    s->average_word_length = calculateAverageWordLength(&words);
    type = detectFileType(data, size);
    s->is_binary = strcmp(type, "text") != 0 && strcmp(type, "empty") != 0;
    freeWordList(&words);
    return FA_OK;
}

FaStatus analyzeFile(const char *path, FileStats *stats)
{
    unsigned char *data;
    size_t size;
    FaStatus status;

    if (!stats) return FA_ERR_ARG;
    status = faReadFile(path, &data, &size);
    if (status != FA_OK) return status;
    status = analyzeBuffer(data, size, stats);
    free(data);
    return status;
}

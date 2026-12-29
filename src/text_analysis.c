#include "text_analysis.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Explicit ASCII tests give the same results in every locale. */
static int isLetter(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static int isNumber(unsigned char c) { return c >= '0' && c <= '9'; }
static int isBlank(unsigned char c)  { return c == ' ' || (c >= '\t' && c <= '\r'); }
static int isWordByte(unsigned char c)
{
    return isLetter(c) || isNumber(c) || c == '\'' || c >= 0x80;
}

static size_t countMatching(const unsigned char *data, size_t size,
                            int (*test)(unsigned char))
{
    size_t i, n = 0;
    if (!data) return 0;
    for (i = 0; i < size; i++)
        if (test(data[i])) n++;
    return n;
}

size_t countAlphabets(const unsigned char *d, size_t n)  { return countMatching(d, n, isLetter); }
size_t countDigits(const unsigned char *d, size_t n)     { return countMatching(d, n, isNumber); }
size_t countWhitespace(const unsigned char *d, size_t n) { return countMatching(d, n, isBlank); }

size_t countSpecialCharacters(const unsigned char *d, size_t n)
{
    if (!d) return 0;
    return n - countAlphabets(d, n) - countDigits(d, n) - countWhitespace(d, n);
}

static int byText(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int byCount(const void *a, const void *b)
{
    const WordCount *x = a, *y = b;
    if (x->count != y->count) return x->count < y->count ? 1 : -1;
    return strcmp(x->word, y->word);
}

/* Copy and split the text, sort the words, then count equal neighbours.
 * Time O(n + w log w) comparisons; extra memory O(n + w). */
FaStatus getWordFrequency(const unsigned char *data, size_t size, WordList *list)
{
    char **tokens = NULL;
    size_t i, count = 0, unique = 0;

    if (!list) return FA_ERR_ARG;
    memset(list, 0, sizeof *list);
    if (size == 0) return FA_OK;
    if (!data) return FA_ERR_ARG;
    if (size == SIZE_MAX) return FA_ERR_MEMORY;

    list->storage = malloc(size + 1);
    if (!list->storage) return FA_ERR_MEMORY;
    for (i = 0; i < size; i++) {
        unsigned char c = data[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        list->storage[i] = isWordByte(c) ? (char)c : '\0';
        if (isWordByte(c) && (i == 0 || !isWordByte(data[i - 1]))) count++;
    }
    list->storage[size] = '\0';
    if (count == 0) return FA_OK;

    if (count <= SIZE_MAX / sizeof *list->items) {
        tokens = malloc(count * sizeof *tokens);
        list->items = malloc(count * sizeof *list->items);
    }
    if (!tokens || !list->items) {
        free(tokens);
        freeWordList(list);
        return FA_ERR_MEMORY;
    }

    list->total = count;
    count = 0;
    for (i = 0; i < size; i++)
        if (list->storage[i] && (i == 0 || !list->storage[i - 1]))
            tokens[count++] = &list->storage[i];
    qsort(tokens, count, sizeof *tokens, byText);

    for (i = 0; i < count; i++) {
        if (unique && !strcmp(list->items[unique - 1].word, tokens[i])) {
            list->items[unique - 1].count++;
        } else {
            list->items[unique].word = tokens[i];
            list->items[unique++].count = 1;
        }
    }
    list->size = unique;
    qsort(list->items, unique, sizeof *list->items, byCount);
    free(tokens);
    return FA_OK;
}

void freeWordList(WordList *list)
{
    if (!list) return;
    free(list->items);
    free(list->storage);
    memset(list, 0, sizeof *list);
}

const WordCount *getMostFrequentWord(const WordList *list)
{
    return (list && list->size) ? &list->items[0] : NULL;
}

void getCharacterFrequency(const unsigned char *data, size_t size,
                           size_t counts[FA_CHAR_RANGE])
{
    size_t i;
    if (!counts) return;
    memset(counts, 0, FA_CHAR_RANGE * sizeof counts[0]);
    if (!data) return;
    for (i = 0; i < size; i++) counts[data[i]]++;
}

/* One pass, O(n) time and O(1) memory. */
static void lineExtremes(const unsigned char *data, size_t size,
                         size_t *longest, size_t *shortest)
{
    size_t i, start = 0, length;
    int first = 1;

    *longest = *shortest = 0;
    if (!data) return;
    for (i = 0; i <= size; i++) {
        if (i < size && data[i] != '\n') continue;
        if (i == size && start == size) break; /* no extra empty line */
        length = i - start;
        if (i < size && length && data[i - 1] == '\r') length--;
        if (length > *longest) *longest = length;
        if (first || length < *shortest) *shortest = length;
        first = 0;
        start = i + 1;
    }
}

size_t getLongestLine(const unsigned char *data, size_t size)
{
    size_t longest, shortest;
    lineExtremes(data, size, &longest, &shortest);
    return longest;
}

size_t getShortestLine(const unsigned char *data, size_t size)
{
    size_t longest, shortest;
    lineExtremes(data, size, &longest, &shortest);
    return shortest;
}

double calculateAverageWordLength(const WordList *list)
{
    size_t i;
    double sum = 0.0;
    if (!list || list->total == 0) return 0.0;
    for (i = 0; i < list->size; i++)
        sum += (double)strlen(list->items[i].word) * (double)list->items[i].count;
    return sum / (double)list->total;
}

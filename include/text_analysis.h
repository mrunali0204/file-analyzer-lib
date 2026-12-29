#ifndef FA_TEXT_ANALYSIS_H
#define FA_TEXT_ANALYSIS_H
#include "analyzer.h"

#define FA_CHAR_RANGE 256

typedef struct { const char *word; size_t count; } WordCount;

/** Words sorted by count (highest first), then alphabetically. */
typedef struct {
    WordCount *items;
    size_t size;    /* distinct words */
    size_t total;   /* all word occurrences */
    char *storage;  /* owns the text that items point into */
} WordList;

/* ASCII classes. The four counts always add up to the byte count. */
size_t countAlphabets(const unsigned char *data, size_t size);
size_t countDigits(const unsigned char *data, size_t size);
size_t countWhitespace(const unsigned char *data, size_t size);
/** Everything else: punctuation, control and non-ASCII bytes. */
size_t countSpecialCharacters(const unsigned char *data, size_t size);

/** Words are ASCII letters, digits, apostrophes and non-ASCII bytes,
 *  lowercased (ASCII only). Release the result with freeWordList(). */
FaStatus getWordFrequency(const unsigned char *data, size_t size, WordList *list);
void freeWordList(WordList *list);
/** NULL if there are no words. */
const WordCount *getMostFrequentWord(const WordList *list);
/** Fills counts[byte value]. */
void getCharacterFrequency(const unsigned char *data, size_t size,
                           size_t counts[FA_CHAR_RANGE]);
/** Line lengths exclude "\n" and "\r\n". Return 0 for empty input. */
size_t getLongestLine(const unsigned char *data, size_t size);
size_t getShortestLine(const unsigned char *data, size_t size);
/** Average length in bytes of the words in the list. */
double calculateAverageWordLength(const WordList *list);
#endif

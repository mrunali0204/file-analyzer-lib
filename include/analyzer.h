#ifndef FA_ANALYZER_H
#define FA_ANALYZER_H
#include <stddef.h>

/** Result code returned by fallible library functions. */
typedef enum {
    FA_OK = 0, FA_ERR_ARG, FA_ERR_OPEN, FA_ERR_READ, FA_ERR_MEMORY, FA_ERR_WRITE
} FaStatus;

/** Analysis results. All lengths are in bytes. */
typedef struct {
    size_t bytes, code_points; /* code_points is meaningful for valid UTF-8 */
    size_t lines, words;
    size_t alphabets, digits, whitespace, special;
    size_t longest_line, shortest_line;
    double average_word_length;
    int is_binary;
} FileStats;

/** Human-readable message for a status code. */
const char *faStatusMessage(FaStatus status);
/** Loads a whole file. On FA_OK the caller must free(*data). */
FaStatus faReadFile(const char *path, unsigned char **data, size_t *size);

/** Number of bytes (not Unicode characters). */
size_t countCharacters(const unsigned char *data, size_t size);
/** Number of UTF-8 code points (bytes that are not continuation bytes). */
size_t countCodePoints(const unsigned char *data, size_t size);
/** Lines, counting a final line that has no trailing newline. */
size_t countLines(const unsigned char *data, size_t size);
/** Runs of non-whitespace bytes, like `wc -w`. */
size_t countWords(const unsigned char *data, size_t size);
/** Size of a file in bytes. */
FaStatus getFileSize(const char *path, size_t *size);
/** "empty", "pdf", "png", "jpeg", "zip", "binary" or "text". */
const char *detectFileType(const unsigned char *data, size_t size);

/** Analyzes memory; used by the CLI, tests and WebAssembly. */
FaStatus analyzeBuffer(const unsigned char *data, size_t size, FileStats *stats);
/** Reads a file, then calls analyzeBuffer(). */
FaStatus analyzeFile(const char *path, FileStats *stats);
#endif

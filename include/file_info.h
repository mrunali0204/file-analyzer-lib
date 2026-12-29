#ifndef FA_FILE_INFO_H
#define FA_FILE_INFO_H
#include "analyzer.h"

typedef struct {
    int identical;
    size_t first_difference; /* byte offset, valid if not identical */
    size_t size_a, size_b;
} CompareResult;

/** Points into path, after the last '/' or '\\'. */
const char *getFileName(const char *path);
/** Extension without the dot, or "" if none. */
const char *getFileExtension(const char *path);
FaStatus compareFiles(const char *a, const char *b, CompareResult *result);
/** Analyzes count files; stats[i] and status[i] match paths[i]. */
FaStatus analyzeMultipleFiles(const char *const *paths, size_t count,
                              FileStats *stats, FaStatus *status);
#endif


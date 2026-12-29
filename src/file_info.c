#include "file_info.h"
#include <stdlib.h>
#include <string.h>

const char *getFileName(const char *path)
{
    const char *p, *name = path;
    if (!path) return "";
    for (p = path; *p; p++)
        if (*p == '/' || *p == '\\') name = p + 1;
    return name;
}

const char *getFileExtension(const char *path)
{
    const char *name = getFileName(path);
    const char *dot = strrchr(name, '.');
    return (dot && dot != name) ? dot + 1 : "";
}

FaStatus compareFiles(const char *a, const char *b, CompareResult *result)
{
    unsigned char *x = NULL, *y = NULL;
    size_t i = 0, shorter;
    FaStatus status;

    if (!a || !b || !result) return FA_ERR_ARG;
    memset(result, 0, sizeof *result);
    status = faReadFile(a, &x, &result->size_a);
    if (status == FA_OK) status = faReadFile(b, &y, &result->size_b);
    if (status == FA_OK) {
        shorter = result->size_a < result->size_b ? result->size_a : result->size_b;
        while (i < shorter && x[i] == y[i]) i++;
        result->identical = result->size_a == result->size_b && i == shorter;
        result->first_difference = i;
    }
    free(x);
    free(y);
    return status;
}

FaStatus analyzeMultipleFiles(const char *const *paths, size_t count,
                              FileStats *stats, FaStatus *status)
{
    size_t i;
    FaStatus first = FA_OK;
    if (!paths || !stats || !status) return FA_ERR_ARG;
    for (i = 0; i < count; i++) {
        status[i] = analyzeFile(paths[i], &stats[i]);
        if (first == FA_OK) first = status[i];
    }
    return first; /* first failure, if any; other files are still analyzed */
}



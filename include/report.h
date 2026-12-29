#ifndef FA_REPORT_H
#define FA_REPORT_H
#include <stdio.h>
#include "analyzer.h"

/* Each writes one report to an open stream and returns FA_ERR_WRITE on failure. */
FaStatus generateTextReport(FILE *out, const char *name, const FileStats *stats);
FaStatus generateCSVReport(FILE *out, const char *name, const FileStats *stats);
FaStatus generateJSONReport(FILE *out, const char *name, const FileStats *stats);
#endif

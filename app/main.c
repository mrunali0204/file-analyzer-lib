// #include <stdio.h>
// #include <ctype.h>  // for isspace()
// #include "analyzer.h"

// // functions declarations
// long int countCharacters(FILE *fp);

// int main(void)
// {
//     // step 1) create file
//     // step 2) fopen()
//     // step 3) fgetc()
//     // step 4) fgets()
//     // step 2) fclose()



//     // code
//     FILE *fp = NULL;

//     //=======================================
    
//     fp = fopen("test.txt", "r");
//     // fp = fopen("test.txt", "w");

//     if(fp == NULL)
//     {
//         printf("no file found\n");
//         return -1;
//     }

//     printf("file opened\n\n");

//     //=======================================
    
//     printf("fgetc: File content:\n\n");
    
//     int ch;
    
//     while ((ch = fgetc(fp)) != EOF)
//     {
//         printf("%c", ch);
//     }
    
//     printf("==================\n\n");

//     //=======================================

//     // Reset file pointer to beginning
//     rewind(fp);

//     char buffer[100];

//     printf("fgets: file content:\n\n");

//     while(fgets(buffer, sizeof(buffer), fp) != NULL)
//     {
//         printf("%s", buffer);
//     }
    
//     printf("==================\n\n");

//     //=======================================
    
//     // Move file pointer to end

//     fseek(fp, 0, SEEK_END);

//     long int fileSize = ftell(fp);

//     printf("\nFile Size: %ld bytes\n", fileSize);

//     rewind(fp);
    
//     printf("==================\n\n");

//     //=======================================
    
//     int ch1;
//     long int charCount = 0;

//     rewind(fp);

//     while((ch1 = fgetc(fp)) != EOF)
//     {
//         charCount++;
//     }

//     printf("\nTotal Characters: %ld\n", charCount);
    
//     printf("==================\n\n");
//     //=======================================

//     int ch2;
//     long int lineCount = 0;

//     rewind(fp);

//     while((ch2 = fgetc(fp)) != EOF)
//     {
//         if(ch2 == '\n')
//         {
//             lineCount++;
//         }
//     }

//     printf("\nTotal Lines: %ld\n", lineCount);

//     printf("==================\n\n");
//     //=======================================

//     int ch3;
//     long int wordCount = 0;
//     int inWord = 0;

//     rewind(fp);

//     while((ch3 = fgetc(fp)) != EOF)
//     {
//         if(isspace(ch3))
//         { 
//             inWord = 0;
//         }
//         else if(inWord == 0)
//         {
//             wordCount++;
//             inWord = 1;
//         }
//     }

//     printf("\nTotal Words: %ld\n", wordCount);

//     printf("==================\n\n");
//     //=======================================

//     long int totalCharacters = countCharacters(fp);

//     printf("\nTotal Characters by function from analyzer.c : %ld\n", totalCharacters);

//     printf("==================\n\n");
//     //=======================================

//     // fclose()
//     fclose(fp);

//     return 0;
// }


// /*
// OUTPUT :


// */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_info.h"
#include "report.h"
#include "text_analysis.h"

static void usage(FILE *out)
{
    fputs("Usage:\n  file-analyzer <file>\n  file-analyzer --json <file>\n"
          "  file-analyzer --csv <file>\n  file-analyzer --compare <a> <b>\n"
          "  file-analyzer --multiple <file>...\n  file-analyzer --help\n", out);
}

static int fail(const char *what, FaStatus status)
{
    fprintf(stderr, "Error: %s: %s\n", what, faStatusMessage(status));
    return 1;
}

/* Top 10 words and characters. */
static FaStatus printFrequencies(const unsigned char *data, size_t size)
{
    WordList words;
    size_t counts[FA_CHAR_RANGE], i, n;
    FaStatus status = getWordFrequency(data, size, &words);
    if (status != FA_OK) return status;

    puts("\nTop words:");
    for (i = 0; i < words.size && i < 10; i++)
        printf("  %-20s %zu\n", words.items[i].word, words.items[i].count);
    freeWordList(&words);

    puts("\nTop characters:");
    getCharacterFrequency(data, size, counts);
    for (n = 0; n < 10; n++) {
        size_t best = 0;
        for (i = 33; i < 127; i++)   /* visible ASCII only */
            if (counts[i] > counts[best]) best = i;
        if (!counts[best] || best == 0) break;
        printf("  %c  %zu\n", (int)best, counts[best]);
        counts[best] = 0;
    }
    return FA_OK;
}

static int report(const char *path, const char *mode)
{
    unsigned char *data;
    size_t size;
    FileStats stats;
    FaStatus status = faReadFile(path, &data, &size);
    if (status != FA_OK) return fail(path, status);

    status = analyzeBuffer(data, size, &stats);
    if (status == FA_OK) {
        if (!strcmp(mode, "--json"))
            status = generateJSONReport(stdout, getFileName(path), &stats);
        else if (!strcmp(mode, "--csv"))
            status = generateCSVReport(stdout, getFileName(path), &stats);
        else {
            status = generateTextReport(stdout, getFileName(path), &stats);
            if (status == FA_OK && !stats.is_binary)
                status = printFrequencies(data, size);
        }
    }
    free(data);
    return status == FA_OK ? 0 : fail(path, status);
}

int main(int argc, char **argv)
{
    int i, code = 0;

    if (argc == 2 && !strcmp(argv[1], "--help")) { usage(stdout); return 0; }
    if (argc == 4 && !strcmp(argv[1], "--compare")) {
        CompareResult r;
        FaStatus status = compareFiles(argv[2], argv[3], &r);
        if (status != FA_OK) return fail("compare", status);
        if (r.identical) puts("Files are identical.");
        else printf("Files differ at byte %zu (sizes %zu and %zu).\n",
                    r.first_difference, r.size_a, r.size_b);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--multiple")) {
        for (i = 2; i < argc; i++) {
            if (report(argv[i], "")) code = 1;
            putchar('\n');
        }
        return code;
    }
    if (argc == 3 && (!strcmp(argv[1], "--json") || !strcmp(argv[1], "--csv")))
        return report(argv[2], argv[1]);
    if (argc == 2 && argv[1][0] != '-') return report(argv[1], "");
    usage(stderr);
    return 2;
}

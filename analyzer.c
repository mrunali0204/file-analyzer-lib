// header files
#include <stdio.h>
#include "analyzer.h"

// function definition

long int countCharacters(FILE *fp)
{
    int ch;
    long int charCount = 0;

    rewind(fp);

    while((ch = fgetc(fp)) != EOF)
    {
        charCount++;
    }

    return charCount;
}


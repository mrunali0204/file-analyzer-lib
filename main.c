#include <stdio.h>
#include <ctype.h>  // for isspace()
#include "analyzer.h"

// functions declarations
long int countCharacters(FILE *fp);

int main(void)
{
    // step 1) create file
    // step 2) fopen()
    // step 3) fgetc()
    // step 4) fgets()
    // step 2) fclose()



    // code
    FILE *fp = NULL;

    //=======================================
    
    fp = fopen("test.txt", "r");
    // fp = fopen("test.txt", "w");

    if(fp == NULL)
    {
        printf("no file found\n");
        return -1;
    }

    printf("file opened\n\n");

    //=======================================
    
    printf("fgetc: File content:\n\n");
    
    int ch;
    
    while ((ch = fgetc(fp)) != EOF)
    {
        printf("%c", ch);
    }
    
    printf("==================\n\n");

    //=======================================

    // Reset file pointer to beginning
    rewind(fp);

    char buffer[100];

    printf("fgets: file content:\n\n");

    while(fgets(buffer, sizeof(buffer), fp) != NULL)
    {
        printf("%s", buffer);
    }
    
    printf("==================\n\n");

    //=======================================
    
    // Move file pointer to end

    fseek(fp, 0, SEEK_END);

    long int fileSize = ftell(fp);

    printf("\nFile Size: %ld bytes\n", fileSize);

    rewind(fp);
    
    printf("==================\n\n");

    //=======================================
    
    int ch1;
    long int charCount = 0;

    rewind(fp);

    while((ch1 = fgetc(fp)) != EOF)
    {
        charCount++;
    }

    printf("\nTotal Characters: %ld\n", charCount);
    
    printf("==================\n\n");
    //=======================================

    int ch2;
    long int lineCount = 0;

    rewind(fp);

    while((ch2 = fgetc(fp)) != EOF)
    {
        if(ch2 == '\n')
        {
            lineCount++;
        }
    }

    printf("\nTotal Lines: %ld\n", lineCount);

    printf("==================\n\n");
    //=======================================

    int ch3;
    long int wordCount = 0;
    int inWord = 0;

    rewind(fp);

    while((ch3 = fgetc(fp)) != EOF)
    {
        if(isspace(ch3))
        { 
            inWord = 0;
        }
        else if(inWord == 0)
        {
            wordCount++;
            inWord = 1;
        }
    }

    printf("\nTotal Words: %ld\n", wordCount);

    printf("==================\n\n");
    //=======================================

    long int totalCharacters = countCharacters(fp);

    printf("\nTotal Characters by function from analyzer.c : %ld\n", totalCharacters);

    printf("==================\n\n");
    //=======================================

    // fclose()
    fclose(fp);

    return 0;
}


/*
OUTPUT :


*/


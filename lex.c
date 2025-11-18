#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// ====== DEFINE MAX CONSTRAINTS ======
#define MAX_CHARACTERS 11
#define MAX_NUMBERS 5

typedef enum
{
    skipsym = 1,  // Skip / ignore token
    identsym,     // Identifier
    numbersym,    // Number
    plussym,      // +
    minussym,     // -
    multsym,      // *
    slashsym,     // /
    eqsym,        // =
    neqsym,       // <>
    lessym,       // <
    leqsym,       // <=
    gtrsym,       // >
    geqsym,       // >=
    lparentsym,   // (
    rparentsym,   // )
    commasym,     // ,
    semicolonsym, // ;
    periodsym,    // .
    becomessym,   // :=
    beginsym,     // begin
    endsym,       // end
    ifsym,        // if
    fisym,        // fi
    thensym,      // then
    whilesym,     // while
    dosym,        // do
    callsym,      // call
    constsym,     // const
    varsym,       // var
    procsym,      // procedure
    writesym,     // write
    readsym,      // read
    elsesym,      // else
    evensym,      // even
} TokenType;

int main(int argc, char *argv[])
{
    // ====== COMMAND LINE PARAMETERS HANDLING ======
    if (argc != 2)
    {
        printf("Error: The program accepts only ONE command-line parameter"
               ", which is a input file name: \nCorrect usage: ./lex InputFile.txt\n");
        return 1;
    }
    // ====== FILE READING ======
    // Open the input source program file provided as a command-line argument for reading
    FILE *fptr = fopen(argv[1], "r");
    if (fptr == NULL)
    { // Exit if the file cannot be opened
        printf("Error: Could not open the file.\n");
        return 1;
    }
    char buffer[1000]; // Assuming file size is less than 1000 characters
    size_t bytesRead = fread(buffer, 1, sizeof(buffer) - 1, fptr);
    buffer[bytesRead] = '\0'; // Null-terminate the buffer to make it a valid C- string
    fclose(fptr);             // Close the file as it's no longer needed
    // ====== LEXICAL ANALYSIS SETUP ======
    char *ch = buffer;           // Pointer 'ch' will iterate through the source code buffer
    char lexeme[500];            // Buffer to store the current lexeme being processed.
    char token_stream[500][500]; // To store the tokens for the final "Token List" output
    int stream_sz = 0;           // the number of entries in token_stream
    int token_num;               // Variable to hold the token type number of the current lexeme
    char errtext[20];            // String to hold the error message if a lexical error is found
    // ====== LEXICAL ANALYSIS LOOP ======
    // Loop continues until the end of the source code buffer is reached ('\0')
    while (*ch != '\0')
    {
        // Reset lexeme buffer each iteration
        lexeme[0] = '\0';
        char *lexp = lexeme; // Pointer to build the lexeme string
        // ====== IDENTIFIER OR RESERVED WORD ======
        // Check for an identifier or a reserved word (starts with a letter)
        if (isalpha(*ch))
        {
            // Consume [a-zA-Z][a-zA-Z0-9]*
            while (isalpha(*ch) || isdigit(*ch))
                *lexp++ = *ch++;
            *lexp = '\0'; // Null-terminate the identifier string
            // Check if the identifier is a reserved word
            if (strcmp(lexeme, "begin") == 0)
                token_num = beginsym;
            else if (strcmp(lexeme, "end") == 0)
                token_num = endsym;
            else if (strcmp(lexeme, "if") == 0)
                token_num = ifsym;
            else if (strcmp(lexeme, "fi") == 0)
                token_num = fisym;
            else if (strcmp(lexeme, "then") == 0)
                token_num = thensym;
            else if (strcmp(lexeme, "while") == 0)
                token_num = whilesym;
            else if (strcmp(lexeme, "do") == 0)
                token_num = dosym;
            else if (strcmp(lexeme, "call") == 0)
                token_num = callsym;
            else if (strcmp(lexeme, "const") == 0)
                token_num = constsym;
            else if (strcmp(lexeme, "var") == 0)
                token_num = varsym;
            else if (strcmp(lexeme, "procedure") == 0)
                token_num = procsym;
            else if (strcmp(lexeme, "write") == 0)
                token_num = writesym;
            else if (strcmp(lexeme, "read") == 0)
                token_num = readsym;
            else if (strcmp(lexeme, "else") == 0)
                token_num = elsesym;
            else if (strcmp(lexeme, "even") == 0)
                token_num = evensym;
            // It's not a reserved word, so it's an identifier. Check for length error
            else
                token_num = (strlen(lexeme) > MAX_CHARACTERS) ? skipsym : identsym;
            // If the identifier is too long, set the appropriate error message
            if (token_num == skipsym)
                strcpy(errtext, "Identifier too long");
        }
        // ====== NUMBER ======
        // Check for a number (starts with a digit)
        else if (isdigit(*ch))
        {
            // Consume [0-9]+
            while (isdigit(*ch))
                *lexp++ = *ch++;
            *lexp = '\0'; // Null-terminate the number string
            // Check for length error
            token_num = (strlen(lexeme) > MAX_NUMBERS) ? skipsym : numbersym;
            // If the number is too long, set the appropriate error message
            if (token_num == skipsym)
                strcpy(errtext, "Number too long");
        }
        // ====== SPECIAL SYMBOL / COMMENT / WHITESPACE ======
        else
        {
            // Skip whitespace characters (space, tab, newline, carriage return)
            if (isspace(*ch))
            {
                ch++;
                continue; // Go to the next iteration of the while loop
            }
            else if (*ch == '+')
                token_num = plussym;
            else if (*ch == '-')
                token_num = minussym;
            else if (*ch == '*')
                token_num = multsym;
            // Handle '/' and '/*' (start of a comment)
            else if (*ch == '/')
                token_num = (*(ch + 1) == '*') ? 0 : slashsym; // 0 is a flag for a comment.
            else if (*ch == '=')
                token_num = eqsym;
            // Handle '<', '<>', and '<='
            else if (*ch == '<')
                token_num = (*(ch + 1) == '>') ? neqsym : (*(ch + 1) == '=') ? leqsym
                                                                             : lessym;
            // Handle '>' and '>='
            else if (*ch == '>')
                token_num = (*(ch + 1) == '=') ? geqsym : gtrsym;
            else if (*ch == '(')
                token_num = lparentsym;
            else if (*ch == ')')
                token_num = rparentsym;
            else if (*ch == ',')
                token_num = commasym;
            else if (*ch == ';')
                token_num = semicolonsym;
            else if (*ch == '.')
                token_num = periodsym;
            else if (*ch == ':' && *(ch + 1) == '=')
                token_num = becomessym;
            // If none of the above, it's an invalid symbol
            else
                token_num = skipsym;
            // If the token maybe a comment
            if (token_num == 0)
            {
                char *start = ch; // Store where '/' is, in case not find */
                ch += 2;          // Skip the '/*'
                // Loop until the end-of-comment '*/' is found or end of input (to avoid infinite loop)
                while (*ch != '\0' && !(*ch == '*' && *(ch + 1) == '/'))
                    ch++;
                // If comment is unclosed, go back and treat '/' as slashsym
                if (*ch == '\0')
                {
                    token_num = slashsym;
                    ch = start;
                }
                else
                {
                    ch += 2;  // Found the end-of-comment '*/', skip it
                    continue; // Go to the next iteration of the while loop
                }
            }
            // If the token is NOT a comment
            *lexp++ = *ch++; // Add the first character of the symbol to the lexeme
            // If it's a two-char operator, append the second char
            if (token_num == neqsym || token_num == leqsym || token_num == geqsym ||
                token_num == becomessym)
                *lexp++ = *ch++;
            *lexp = '\0'; // Null-terminate the symbol string
            // If the symbol is invalid, set the appropriate error message
            if (token_num == skipsym)
                strcpy(errtext, "Invalid symbols");
        }
        // Store the token number in the 'result' array for the final Token List
        sprintf(token_stream[stream_sz++], "%d", token_num);
        // For identifiers and numbers, also store their value/name in the 'result' array
        if (token_num == numbersym || token_num == identsym)
            sprintf(token_stream[stream_sz++], "%s", lexeme);
    }
    fptr = fopen("tokens.txt", "w");
    if (fptr == NULL)
    {
        printf("Error opening file!\n");
    }
    for (int j = 0; j < stream_sz; j++)
    {
        fprintf(fptr, "%s ", token_stream[j]);
    }
    fclose(fptr);
    return 0;
}

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define MAX_SYMBOL_TABLE_SIZE 500
#define MAX_CODE 1000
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

typedef struct
{
    int kind;      // const = 1, var = 2, proc = 3
    char name[12]; // name up to 11 chars
    int val;       // number (ASCII value)
    int level;     // L level
    int addr;      // M address
    int mark;      // to indicate unavailable or deleted, = 0 means available, = 1 means unavailable
} symbol;

// ===== PM/0 opcodes (numeric) =====
enum
{
    LIT = 1,
    OPR,
    LOD,
    STO,
    CAL,
    INC,
    JMP,
    JPC,
    SYS
}; // PM/0 opcodes

enum
{
    WRITE = 1,
    READ,
    HALT
}; // SYS M values

enum
{
    RTN,
    ADD,
    SUB,
    MUL,
    DIV,
    EQL,
    NEQ,
    LSS,
    LEQ,
    GTR,
    GEQ,
    EVEN,
}; // OPR M values

typedef struct
{
    int op, L, M;
} assembly_code; // PM/0 instruction format

symbol symbol_table[MAX_SYMBOL_TABLE_SIZE];
symbol *symbol_table_ptr = symbol_table;
int element_count = 0;
assembly_code code[MAX_CODE]; // PM/0 code array
int code_index = 0;           // Current index in code array
char *token;                  // Pointer to store each token
char errtext[256];            // String to hold error message
void handleError();           // Function to handle errors
int current_lex_level = -1;    // Current lexical level
int main_start_addr = 0;      // Address of main program start

/// Function Prototypes
char *getNextToken();                            // Function to get the next token
void program(void);                              // Function to process 'program' rule
void block(void);                                // Function to process 'block' rule
void const_declaration(void);                    // Function to process 'const-declaration' rule
int var_declaration(void);                       // Function to process 'var-declaration' rule
void statement(void);                            // Function to process 'statement' rule
void condition(void);                            // Function to process 'condition' rule
void expression(void);                           // Function to process 'expression' rule
void term(void);                                 // Function to process 'term' rule
void factor(void);                               // Function to process 'factor' rule
int checkSymbolTable(char *name);                // Function to check symbol table for a name
void addConstToSymbolTable(char *name, int val, int lex_level); // Function to add constant to symbol table
void addVarToSymbolTable(char *name, int lex_level, int addr);  // Function to add variable to symbol table
void addProcToSymbolTable(char *name, int lex_level, int addr); // Function to add procedure to symbol table
void emit(int op, int L, int M);                 // Function to emit PM/0 instruction
void printAssemblyCode();                        // Function to print assembly code
void printSymbolTable();                         // Function to print symbol table
void writeAssemblyToFile();                      // Function to write assembly code to elf.txt
void procedure_declaration();                    // Function to process 'procedure-declaration' rule    
void checkSkipsym();                             // Function to check for skipsym
int checkSymbolAtCurrentLevel(char *name, int current_lex_level); // Function to check symbol at current level

/// Function Implementations
void printAssemblyCode()
{ // Function to print assembly code
    printf("\nAssembly Code:\n");
    printf("%6s %6s %6s %6s\n", "Line", "OP", "L", "M");
    char *op_names[] = {
        "", "LIT", "OPR", "LOD", "STO", "CAL", "INC", "JMP", "JPC", "SYS"};
    for (int i = 0; i < code_index; i++)
    {
        printf("%6d %6s %6d %6d\n", i, op_names[code[i].op], code[i].L, code[i].M);
    }
}

void printSymbolTable()
{ // Function to print symbol table
    printf("\nSymbol Table:\n\n");
    printf("%6s | %10s | %6s | %6s | %6s | %6s\n", "Kind", "Name", "Val", "Level",
           "Address", "Mark");
    printf("--------------------------------------------------------\n");
    for (int i = 0; i < element_count; i++)
    {
        printf("%6d | %10s | %6d | %6d | %6d | %6d\n",
               symbol_table[i].kind,
               symbol_table[i].name,
               symbol_table[i].val,
               symbol_table[i].level,
               symbol_table[i].addr,
               symbol_table[i].mark);
    }
}

void writeAssemblyToFile()
{ // Function to write assembly code to elf.txt
    FILE *fptr = fopen("elf.txt", "w");
    if (fptr == NULL)
    {
        printf("Error: Could not open the file.\n");
        return;
    }
    for (int i = 0; i < code_index; i++)
    {
        fprintf(fptr, "%d %d %d\n", code[i].op, code[i].L, code[i].M);
    }
    fclose(fptr);
}

void handleError()
{                                       // Function to handle errors
    printf("%s\n", errtext);            // Print error message to console
    FILE *fptr = fopen("elf.txt", "w"); // Write error message to elf.txt
    if (fptr == NULL)
    { // Exit if the file cannot be opened
        printf("Error: Could not open the file.\n");
        return;
    }
    fprintf(fptr, "%s\n", errtext); // Write error message to file
    fclose(fptr);                   // Close the file
    exit(1);                        // Exit the program
}

char *getNextToken()
{
    if (token)
    {                              // if there are more tokens
        token = strtok(NULL, " "); // get next token
    }
    return token; // return the current token
}

void checkSkipsym()
{
    if(token && strcmp(token, "1") == 0){
        strcpy(errtext, "Error: Scanning error detected by lexer (skipsym present)");
        handleError();
    }
}

int checkSymbolTable(char *name)
{
    for(int i = element_count -1; i >=0; i--){
        if(symbol_table[i].mark == 0 && strcmp(symbol_table[i].name, name) == 0){
            return i;
        }
    }
    return -1; // not found
}

int checkSymbolAtCurrentLevel(char *name, int current_lex_level)
{
    for(int i = element_count -1; i >=0; i--){
        if(symbol_table[i].mark == 0 && symbol_table[i].level == current_lex_level && strcmp(symbol_table[i].name, name) == 0){
            return i;
        }
        if(symbol_table[i].level < current_lex_level)
            break;
    }
    return -1; // not found
}

void program()
{
    emit(JMP, 0, 0); // Jump to the start of the main program
    int jmpToMainIdx = code_index - 1; // store index of main JMP instruction
    block();         // process block
    code[jmpToMainIdx].M = main_start_addr; // backpatch main JMP instruction
    if (!token || atoi(token) != periodsym)
    { // error
        strcpy(errtext, "Error: program must end with period");
        handleError();
    }
    emit(SYS, 0, HALT); // emit HALT
    for (int i = 0; i < element_count; i++)
        symbol_table[i].mark = 1; // mark all symbols as unavailable
}

void block()
{
    current_lex_level++;               // increase lexical level
    int this_lex_level = current_lex_level; // store current lexical level for symbol table entries

    int jmpIdx = -1;
    if(this_lex_level > 0){
        emit(JMP, 0, 0);               // emit JMP with placeholder
        jmpIdx = code_index - 1;        // store index of JMP instruction to backpatch later
    }

    const_declaration();             // process const declarations
    int numVars = var_declaration(); // process var declarations
    procedure_declaration();        // process procedure declarations

    if(this_lex_level == 0) // set main program start address
        main_start_addr = code_index * 3;

    if(this_lex_level > 0 && jmpIdx != -1)
        code[jmpIdx].M = code_index * 3; // backpatch JMP instruction to jump to after declarations

    emit(INC, 0, 3 + numVars);

    statement(); // process statement

    if(this_lex_level > 0)
        emit(OPR, 0, RTN); // emit RTN

    for(int i = element_count -1; i >=0; i--){ // mark all symbols of this lexical level as unavailable
        if(symbol_table[i].level == this_lex_level)
            symbol_table[i].mark = 1;
    }

    current_lex_level--; // decrease lexical level
}

void addToSymbolTable(int kind, char *name, int val, int level, int addr)
{
    symbol s;
    s.kind = kind;
    strcpy(s.name, name);
    s.val = val;
    s.level = level;
    s.addr = addr;
    s.mark = 0;
    symbol_table[element_count++] = s;
}

void addConstToSymbolTable(char *name, int val, int lex_level)
{
    int kind = 1; // kind = 1 for constants
    int address = 0; // address is 0 for constants in this implementation
    addToSymbolTable(kind, name, val, lex_level, address); // level and addr are 0 for constants in this implementation
}

void addVarToSymbolTable(char *name, int lex_level, int addr)
{
    int kind = 2; // kind = 2 for variables
    int val = 0;  // value is 0 for variables in this implementation
    addToSymbolTable(kind, name, val, lex_level, addr); 
}

void addProcToSymbolTable(char *name, int lex_level, int addr)
{
    int kind = 3; // kind = 3 for procedures
    int val = 0;  // value is 0 for procedures in this implementation
    addToSymbolTable(kind, name, val, lex_level, addr); // kind = 3 for procedure
}

void const_declaration()
{
    if (token && atoi(token) == constsym)
    { // const declaration
        do
        {
            getNextToken();
            if (!token || atoi(token) != identsym)
            { // error
                checkSkipsym();
                strcpy(errtext, "Error: const, var, read, procedure, and call keywords must be followed by identifier");
                handleError();
            }
            char ident_name[12];                // to hold identifier name
            strcpy(ident_name, getNextToken()); // consume identsym and move to identifier / name lexeme then copy the name
            if (checkSymbolAtCurrentLevel(ident_name, current_lex_level) != -1)
            { // error
                strcpy(errtext, "Error: symbol name has already been declared");
                handleError();
            }
            if (getNextToken() == NULL || atoi(token) != eqsym)
            { // error
                strcpy(errtext, "Error: constants must be assigned with =");
                handleError();
            }
            if (getNextToken() == NULL || atoi(token) != numbersym)
            { // error
                checkSkipsym();
                strcpy(errtext, "Error: constants must be assigned an integer value");
                handleError();
            }
            addConstToSymbolTable(ident_name, atoi(getNextToken()), current_lex_level); // consume numbersym and move to number lexeme then add constant to symbol table
            if (getNextToken() == NULL)
                break;
        } while (atoi(token) == commasym); // while there are more constants separated by commas
        if (!token || atoi(token) != semicolonsym)
        { // error
            strcpy(errtext, "Error: constant and variable declarations must be followed by a semicolon");
            handleError();
        }
        getNextToken(); // consume semicolon and move to next token
    }
}

int var_declaration()
{
    int numVars = 0; // number of variables declared
    if (token && atoi(token) == varsym)
    { // var declaration
        do
        {
            numVars++; // increment variable count
            getNextToken();
            if (!token || atoi(token) != identsym)
            { // error
                checkSkipsym();
                strcpy(errtext, "Error: const, var, read, procedure, and call keywords must be followed by identifier");
                handleError();
            }
            if (checkSymbolAtCurrentLevel(getNextToken(), current_lex_level) != -1)
            { // error
                strcpy(errtext, "Error: symbol name has already been declared");
                handleError();
            }
            addVarToSymbolTable(token, current_lex_level, numVars + 2); // add variable to symboltable with address
            if (getNextToken() == NULL)
                break;
        } while (atoi(token) == commasym); // while there are more variables separated by commas

        if (!token || atoi(token) != semicolonsym)
        { // error
            strcpy(errtext, "Error: constant and variable declarations must be followed by a semicolon");
            handleError();
        }
        getNextToken(); // consume semicolon and move to next token
    }
    return numVars; // return number of variables declared
}

void procedure_declaration()
{
    while (token && atoi(token) == procsym)
    { // procedure declaration
        getNextToken(); // consume procsym and move to procedure identifier / name lexeme
        if (!token || atoi(token) != identsym)
        { // error
            strcpy(errtext, "Error: const, var, read, procedure, and call keywords must be followed by identifier");
            handleError();
        }

        if (checkSymbolAtCurrentLevel(getNextToken(), current_lex_level) != -1)
        { // error
            strcpy(errtext, "Error: symbol name has already been declared");
            handleError();
        }

        // add procedure to symbol table
        addProcToSymbolTable(token, current_lex_level, code_index * 3);

        getNextToken(); // consume identsym and move to procedure name lexeme
        if (!token || atoi(token) != semicolonsym)
        { // error
            strcpy(errtext, "Error: procedure declaration must be followed by a semicolon");
            handleError();
        }
        getNextToken(); // consume semicolon and move to next token

        block(); // process block

        if (!token || atoi(token) != semicolonsym)
        { // error
            strcpy(errtext, "Error: procedure declaration must be followed by a semicolon");
            handleError();
        }
        getNextToken(); // consume semicolon and move to next token
    }
}

void statement()
{
    if (!token)
        return;
    if (atoi(token) == identsym)
    {                                                  // identifier statement
        int symIdx = checkSymbolTable(getNextToken()); // consume identsym and move to expression identifier / name lexeme then check symbol table using the name
        if (symIdx == -1)
        { // error
            strcpy(errtext, "Error: undeclared identifier");
            handleError();
        }
        if (symbol_table[symIdx].kind != 2)
        { // not a var
            strcpy(errtext, "Error: only variable values may be altered");
            handleError();
        }
        if (getNextToken() == NULL || atoi(token) != becomessym)
        { // consume identifier / name lexeme and move to becomessym
            strcpy(errtext, "Error: assignment statements must use :=");
            handleError();
        }
        getNextToken();                          // consume ':=' and move to expression
        expression();                            // process expression
        int L = current_lex_level - symbol_table[symIdx].level;
        int addr = symbol_table[symIdx].addr;
        emit(STO, L, addr); // emit STO
        return;
    }
    else if(atoi(token) == callsym)
    { // call statement
        getNextToken(); // consume callsym and move to procedure identifier / name lexeme
        if(!token || atoi(token) != identsym)
        { // error
            strcpy(errtext, "Error: const, var, read, procedure, and call keywords must be followed by identifier");
            handleError();
        }
        int symIdx = checkSymbolTable(getNextToken()); // check symbol table using the name
        if (symIdx == -1)
        { // error
            strcpy(errtext, "Error: undeclared identifier");
            handleError();
        }
        if (symbol_table[symIdx].kind != 3)
        { // not a procedure
            strcpy(errtext, "Error: call statement may only target procedures");
            handleError();
        }
        int L = current_lex_level - symbol_table[symIdx].level;
        int addr = symbol_table[symIdx].addr;
        emit(CAL, L, addr); // emit CAL, L = current_lex_level - symbol.level, M = symbol.addr
        getNextToken();                          // consume procedure identifier / name lexeme and move to next token
        return;
    }
    else if (atoi(token) == beginsym)
    { // begin...end statement
        do
        {
            getNextToken(); // consume beginsym or semicolon and move to next statement
            statement();    // process statement
            if (!token)
                break;
        } while (atoi(token) == semicolonsym); // while there are more statements

        if (!token || atoi(token) != endsym)
        { // error
            strcpy(errtext, "Error: begin must be followed by end");
            handleError();
        }

        getNextToken(); // consume endsym and move to next token
        return;
    }
    else if (atoi(token) == ifsym)
    {                   // if...then...else...fi statement
        getNextToken(); // consume ifsym and move to condition
        condition(); // process condition

        emit(JPC, 0, 0);             // emit JPC with placeholder
        int jpcIdx = code_index - 1; // store index of JPC instruction

        if (!token || atoi(token) != thensym)
        { // error
            strcpy(errtext, "Error: if must be followed by then");
            handleError();
        }

        getNextToken(); // consume thensym and move to statement
        statement();    // process statement

        if(!token || atoi(token) != elsesym)
        {
            strcpy(errtext, "Error: if statement must include else clause");
            handleError();
        }

        emit(JMP, 0, 0);                 // emit JMP with placeholder
        int jmpIdx = code_index - 1;    // store index of JMP instruction

        code[jpcIdx].M = (code_index) * 3; // patch JPC instruction to jump to the begining of else 

        getNextToken(); // consume else and move to next token
        statement();    // process statement

        if(!token || atoi(token) != fisym)
        {
            strcpy(errtext, "Error: else must be followed by fi");
            handleError();
        }

        code[jmpIdx].M = (code_index) * 3; // patch JMP instruction to jump to after else
        
        getNextToken(); // consume fisym and move to next token
        return;
    }
    else if (atoi(token) == whilesym)
    {                             // while...do statement
        getNextToken();           // consume whilesym and move to condition
        int loopIdx = code_index; // store index of start of loop
        condition();              // process condition

        if (!token || atoi(token) != dosym)
        { // error
            strcpy(errtext, "Error: while must be followed by do");
            handleError();
        }

        getNextToken();                    // consume dosym and move to statement
        int jpcIdx = code_index;           // store index of JPC instruction
        emit(JPC, 0, 0);                   // emit JPC with placeholders
        statement();                       // process statement
        emit(JMP, 0, loopIdx * 3);         // emit JMP to start of loop
        code[jpcIdx].M = (code_index) * 3; // backpatch JPC instruction
        return;
    }
    else if (atoi(token) == readsym)
    { // read statement
        if (getNextToken() == NULL || atoi(token) != identsym)
        { // error
            checkSkipsym();
            strcpy(errtext, "Error: const, var, read, procedure, and call keywords must be followed by identifier");
            handleError();
        }
        int symIdx = checkSymbolTable(getNextToken()); // consume identsym and move to identifier / name lexeme then check symbol table using the name
        if (symIdx == -1)
        {
            strcpy(errtext, "Error: undeclared identifier");
            handleError();
        }
        if (symbol_table[symIdx].kind != 2)
        { // not a var
            strcpy(errtext, "Error: only variable values may be altered");
            handleError();
        }
        getNextToken();                          // consume identifier/name lexeme and move to next token
        emit(SYS, 0, READ);                      // emit READ
        int L = current_lex_level - symbol_table[symIdx].level;
        int addr = symbol_table[symIdx].addr;
        emit(STO, L, addr); // emit STO
        return;
    }
    else if (atoi(token) == writesym)
    {                        // write statement
        getNextToken();      // consume writesym and move to expression
        expression();        // process expression
        emit(SYS, 0, WRITE); // emit WRITE
        return;
    }
}

void condition()
{
    if (!token)
        return;
    if (atoi(token) == evensym)
    {                       // even condition
        getNextToken();     // consume evensym and move to expression
        expression();       // process expression
        emit(OPR, 0, EVEN); // emit EVEN
        return;
    }
    else
    {                 // comparison condition
        expression(); // process first expression
        if (!token)
            return;
        int op_number = (atoi(token) == eqsym) ? EQL 
                        : (atoi(token) == neqsym) ? NEQ // Store op number to emit later
                        : (atoi(token) == lessym)   ? LSS
                        : (atoi(token) == leqsym)   ? LEQ
                        : (atoi(token) == gtrsym)   ? GTR
                        : (atoi(token) == geqsym)   ? GEQ
                        : -1;
        if (op_number != -1)
        {                            // valid comparison operator
            getNextToken();          // consume comparison operator and move to next expression
            expression();            // process second expression
            emit(OPR, 0, op_number); // emit comparison operator
        }
        else
        {
            strcpy(errtext, "Error: condition must contain comparison operator");
            handleError();
        }
    }
}

void expression()
{
    term(); // process first term
    if (!token)
        return;
    while (atoi(token) == plussym || atoi(token) == minussym)
    {                                                      // while token is '+' or '-'
        int op_num = (atoi(token) == plussym) ? ADD : SUB; // store op number to emit later
        getNextToken();                                    // consume '+' or '-' and move to next token
        term();                                            // process next term
        emit(OPR, 0, op_num);                              // emit ADD or SUB
        if (!token)
            break;
    }
}

void term()
{
    factor(); // process first factor
    if (!token)
        return;
    while (atoi(token) == multsym || atoi(token) == slashsym)
    {                                                         // while next token is '*' or '/'
        int op_number = (atoi(token) == multsym) ? MUL : DIV; // store op number to emit later
        getNextToken();                                       // consume '*' or '/' and move to next token
        factor();                                             // process next factor
        emit(OPR, 0, op_number);                              // emit MUL or DIV that was stored earlier
        if (!token)
            break;
    }
}

void factor()
{
    if (!token)
        return;
    if (atoi(token) == identsym)
    {                                                  // identifier
        int symIdx = checkSymbolTable(getNextToken()); // consume identsym and move to identifier / name lexeme then check symbol table using the name
        if (symIdx == -1)
        {
            strcpy(errtext, "Error: undeclared identifier");
            handleError();
        }
        if (symbol_table[symIdx].kind == 1) // const
            emit(LIT, 0, symbol_table[symIdx].val);
        else // var
        {
            int L = current_lex_level - symbol_table[symIdx].level;
            int addr = symbol_table[symIdx].addr;
            emit(LOD, L, addr);
        }

        getNextToken(); // consume identifier/name lexeme and move to next token
    }
    else if (atoi(token) == numbersym)
    {                                       // number
        emit(LIT, 0, atoi(getNextToken())); // consume numbersym and move to number lexeme then emit LIT
        getNextToken();                     // consume number lexeme and move to next token
    }
    else if (atoi(token) == lparentsym)
    {                   // '('
        getNextToken(); // consume lparentsym and move to next token
        expression();   // process expression
        if (!token || atoi(token) != rparentsym)
        {
            strcpy(errtext, "Error: right parenthesis must follow left parenthesis");
            handleError();
        }
        getNextToken(); // consume rparentsym and move to next token
    }
    else
    {
        strcpy(errtext, "Error: arithmetic equations must contain operands, parentheses, numbers, or symbols");
        handleError();
    }
}

void emit(int op, int L, int M)
{                                                   // Function to emit PM/0 instruction
    code[code_index++] = (assembly_code){op, L, M}; // return the index where we placed it
}

int main(int argc, char *argv[])
{
    FILE *fptr = fopen("tokens.txt", "r");
    if (fptr == NULL)
    { // Exit if the file cannot be opened
        printf("Error: Could not open the file.\n");
        return 1;
    }
    char buffer[1000]; // Assuming file size is less than 1000 characters
    size_t bytesRead = fread(buffer, 1, sizeof(buffer) - 1, fptr);
    buffer[bytesRead] = '\0'; // Null-terminate the buffer to make it a valid Cstring
    fclose(fptr);

    // Get the first token
    token = strtok(buffer, " ");
    checkSkipsym();        // Check for skipsym error in case first token is skipsym

    program();             // Start parsing from the 'program' rule
    printAssemblyCode();   // Print the generated assembly code
    printSymbolTable();    // Print the symbol table
    writeAssemblyToFile(); // Write assembly code to elf.txt

    return 0; // Indicate successful execution
}
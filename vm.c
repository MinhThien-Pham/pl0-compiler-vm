#include <stdio.h>
#include <string.h>
#include <stdlib.h>      // For atoi()
#define PAS_SIZE 500     // PAS of fixed size 500
int PAS[PAS_SIZE] = {0}; // Process Address Space initialize all entries to zero
int PC = PAS_SIZE - 1;   // Program Counter starts at the top of PAS
int BP, SP;              // Base Pointer and Stack Pointer
char OPCODE_NAME[4];     // For printing current opcode name

// Helper array for tracking activation record divisions for printing '|'
int DIV_LOCATION[100];

// Struct to represent a single instruction (OP, L, M)
struct Instruction_register
{
    int OP; // Opcode
    int L;  // Lexicographical level (static link)
    int M;  // Modifier
};
struct Instruction_register IR;

// Find base L levels down from the current activation record
int base(int l)
{
    int arb = BP;
    while (l > 0)
    {
        arb = PAS[arb];
        l--;
    }
    return arb;
}

// Print current machine state
// begin_of_stack argument receives end_of_instruction (end of code = start of stack)
// and is used as the starting index to print stack values down to the current SP
void print(int begin_of_stack)
{
    printf("%10s %10d %10d %10d %10d %10d ", OPCODE_NAME, IR.L, IR.M, PC, BP, SP);
    int cur = 0;
    while (begin_of_stack > SP - 1)
    {
        if (begin_of_stack == DIV_LOCATION[cur])
        {
            printf("%5c", '|'); // print AR boundary
            cur++;
        }
        printf("%5d", PAS[begin_of_stack--]); // print stack values
    }
    printf("\n");
}

int main(int argc, char *argv[])
{
    // Check correct usage
    if (argc != 2)
    {
        printf("Error!");
        return 1;
    }
    char line[500];                       // Buffer to read each line from input file
    FILE *txt_file = fopen(argv[1], "r"); // Open the input file on the command line
    if (txt_file == NULL)
    {
        printf("Error opening file %s!\n", argv[1]);
        return 1;
    }
    // Use BP as a loader index. Start at the top of PAS and decrement as we load code.
    // After loading, BP will end up one index below the last M field.
    BP = PC;
    // Reading instructions from the input file line by line
    while (fgets(line, sizeof(line), txt_file))
    {
        line[strcspn(line, "\n")] = '\0';
        const char *delimiter = " "; // Space as a delimiter
        // Parse OP, L, M and store into PAS
        IR.OP = atoi(strtok(line, delimiter)); // split by space
        PAS[BP--] = IR.OP;
        IR.L = atoi(strtok(NULL, delimiter)); // split by space
        PAS[BP--] = IR.L;
        IR.M = atoi(strtok(NULL, delimiter)); // split by space
        PAS[BP--] = IR.M;
        // printf("%d %d %d\n", IR.OP, IR.L, IR.M); // Uncomment to test the fetch
    }
    fclose(txt_file); // Close the file after loading all instructions
    // After loading, BP is now one index below the last M
    // SP should point to last M (BP+1)
    SP = BP + 1;
    int end_of_instruction = BP; // mark end of text segment for fetch loop
    // Print initial values of registers
    printf("%10c %10s %10s %10s %10s %10s %10s\n", ' ', "L", "M", "PC", "BP", "SP",
           "stack");
    printf("%10s %10s %10c %10d %10d %10d\n", "Initial", " values: ", ' ', PC, BP,
           SP);
    int index = 0; // To keep mark of AR boundary
    // Fetch-Execute Cycle
    while (PC != end_of_instruction)
    {
        // Fetch instruction
        IR.OP = PAS[PC--];
        IR.L = PAS[PC--];
        IR.M = PAS[PC--];
        // Decode & Execute
        switch (IR.OP)
        {
        case 1: // LIT Push M onto stack
            strcpy(OPCODE_NAME, "LIT");
            if (IR.L != 0)
            {
                printf("Error: Invalid L!\n");
                return 1;
            }
            SP = SP - 1;
            PAS[SP] = IR.M;
            break;
        case 2: // OPR Arithmetic/logical operations
            if (IR.L != 0)
            {
                printf("Error: Invalid L!\n");
                return 1;
            }
            switch (IR.M)
            {
            case 0: // Return operation
                strcpy(OPCODE_NAME, "RTN");
                SP = BP + 1;
                BP = PAS[SP - 2];
                PC = PAS[SP - 3];
                break;
            case 1: // Addition
                strcpy(OPCODE_NAME, "ADD");
                PAS[SP + 1] = PAS[SP + 1] + PAS[SP];
                SP++;
                break;
            case 2: // Subtraction
                strcpy(OPCODE_NAME, "SUB");
                PAS[SP + 1] = PAS[SP + 1] - PAS[SP];
                SP++;
                break;
            case 3: // Multiplication
                strcpy(OPCODE_NAME, "MUL");
                PAS[SP + 1] = PAS[SP + 1] * PAS[SP];
                SP = SP + 1;
                break;
            case 4: // Integer divison
                strcpy(OPCODE_NAME, "DIV");
                if (PAS[SP] != 0)
                {
                    PAS[SP + 1] = PAS[SP + 1] / PAS[SP];
                    SP++;
                }
                break;
            case 5: // Equality comparison
                strcpy(OPCODE_NAME, "EQL");
                if (PAS[SP + 1] == PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            case 6: // Inequality comparison
                strcpy(OPCODE_NAME, "NEQ");
                if (PAS[SP + 1] != PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            case 7: // Less than comparison
                strcpy(OPCODE_NAME, "LSS");
                if (PAS[SP + 1] < PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            case 8: // Less or equal comparison
                strcpy(OPCODE_NAME, "LEQ");
                if (PAS[SP + 1] <= PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            case 9: // Greater than comparison
                strcpy(OPCODE_NAME, "GTR");
                if (PAS[SP + 1] > PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            case 10: // Greater or equal comparison
                strcpy(OPCODE_NAME, "GEQ");
                if (PAS[SP + 1] >= PAS[SP])
                {
                    PAS[SP + 1] = 1;
                }
                else
                    PAS[SP + 1] = 0;
                SP++;
                break;
            default:
                break;
            }
            break;
        case 3: // LOD Load variable
            strcpy(OPCODE_NAME, "LOD");
            SP = SP - 1;
            PAS[SP] = PAS[base(IR.L) - IR.M];
            break;
        case 4: // STO Store variable
            strcpy(OPCODE_NAME, "STO");
            PAS[base(IR.L) - IR.M] = PAS[SP];
            SP = SP + 1;
            break;
        case 5: // CAL Call procedure
            strcpy(OPCODE_NAME, "CAL");
            PAS[SP - 1] = base(IR.L);   // static link
            PAS[SP - 2] = BP;           // dynamic link
            PAS[SP - 3] = PC;           // return address
            BP = SP - 1;                // new base
            PC = (PAS_SIZE - 1) - IR.M; // jump to code
            DIV_LOCATION[index++] = BP; // mark AR boundary
            break;
        case 6: // INC Allocate locals
            strcpy(OPCODE_NAME, "INC");
            if (IR.L != 0)
            {
                printf("Invalid L!\n");
                return 1;
            }
            SP = SP - IR.M;
            break;
        case 7: // JMP Unconditional jump
            strcpy(OPCODE_NAME, "JMP");
            if (IR.L != 0)
            {
                printf("Error: Invalid L!\n");
                return 1;
            }
            PC = (PAS_SIZE - 1) - IR.M;
            break;
        case 8: // JPC Conditional jump
            strcpy(OPCODE_NAME, "JPC");
            if (IR.L != 0)
            {
                printf("Error: Invalid L!\n");
                return 1;
            }
            if (PAS[SP] == 0)
            {
                PC = (PAS_SIZE - 1) - IR.M;
                SP = SP + 1;
            }
            break;
        case 9: // SYS I/O, halt
            strcpy(OPCODE_NAME, "SYS");
            if (IR.L != 0)
            {
                printf("Error: Invalid L!\n");
                return 1;
            }
            switch (IR.M)
            {
            case 1: // Output integer value at top of stack; then pop.
                printf("Output result is: %d\n", PAS[SP]);
                SP = SP + 1;
                break;
            case 2: // Read an integer from stdin and push it.
                SP = SP - 1;
                printf("Please Enter an Integer: ");
                scanf("%d", &PAS[SP]);
                break;
            case 3:                        // Halt the program
                print(end_of_instruction); // print final state before return
                return 0;
            }
            break;
        default:
            printf("Error: Invalid opcode!\n"); // invalid opcode
            return 1;
        }
        print(end_of_instruction); // Print machine state after each instruction
    }
    return 0;
}
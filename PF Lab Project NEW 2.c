#include <stdio.h>
#include <string.h>

#define TEMP_FILE "temp_xor.tmp"

/* Takes one line of input from the user */
int input(char message[], char text[], int size)
{
    int ch;

    printf("%s", message);

    if (fgets(text, size, stdin) == NULL)
    {
        text[0] = '\0';
        return 0;
    }

    if (strchr(text, '\n') == NULL)
    {
        /* input was too long, throw away the extra characters */
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }
    }

    text[strcspn(text, "\r\n")] = '\0';
    return 1;
}

int fileExists(char name[])
{
    FILE *file = fopen(name, "rb");

    if (file == NULL)
    {
        return 0;
    }

    fclose(file);
    return 1;
}

/* Turns the password into a number, so we can check it later */
unsigned long passwordCode(char password[])
{
    unsigned long code = 0;
    int i;

    for (i = 0; password[i] != '\0'; i++)
    {
        code = code * 31 + (unsigned char)password[i];
    }

    return code;
}

/* Encrypted files start with: XENC <password code> */
int isEncrypted(char name[])
{
    char start[5] = "";
    FILE *file = fopen(name, "rb");

    if (file == NULL)
    {
        return 0;
    }

    fread(start, 1, 4, file);
    fclose(file);

    return strcmp(start, "XENC") == 0;
}

/* XOR every character with the password and write it to the new file.
   The same function is used for encryption and decryption. */
void xorCopy(FILE *source, FILE *target, char password[])
{
    int ch;
    int i = 0;
    int length = strlen(password);

    while ((ch = fgetc(source)) != EOF)
    {
        fputc(ch ^ password[i], target);
        i = (i + 1) % length;
    }
}

/* Replaces the old file with the temporary file */
int replaceFile(char name[])
{
    if (remove(name) != 0)
    {
        printf("Error: File could not be changed.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (rename(TEMP_FILE, name) != 0)
    {
        printf("Error: Your data is saved in %s\n", TEMP_FILE);
        return 0;
    }

    return 1;
}

void encryptFile(char name[])
{
    char password[50], confirm[50];
    FILE *source, *target;
    int failed;

    if (!fileExists(name))
    {
        printf("File not found.\n");
        return;
    }

    if (isEncrypted(name))
    {
        printf("File is already encrypted.\n");
        return;
    }

    input("Enter password: ", password, sizeof(password));
    input("Confirm password: ", confirm, sizeof(confirm));

    if (strlen(password) == 0 || strcmp(password, confirm) != 0)
    {
        printf("Password is empty or does not match.\n");
        return;
    }

    source = fopen(name, "rb");
    target = fopen(TEMP_FILE, "wb");

    if (source == NULL || target == NULL)
    {
        printf("Error: Could not open file.\n");
        if (source != NULL) fclose(source);
        if (target != NULL) fclose(target);
        return;
    }

    fprintf(target, "XENC %lu\n", passwordCode(password));
    xorCopy(source, target, password);

    failed = ferror(source) || ferror(target);
    fclose(source);

    if (fclose(target) != 0 || failed)
    {
        printf("Error: Encryption failed. File was not changed.\n");
        remove(TEMP_FILE);
        return;
    }

    if (replaceFile(name))
    {
        printf("File encrypted successfully!\n");
    }
}

void decryptFile(char name[])
{
    char password[50];
    char header[50];
    unsigned long savedCode;
    FILE *source, *target;
    int failed;

    if (!isEncrypted(name))
    {
        printf("File not found or not encrypted.\n");
        return;
    }

    input("Enter password: ", password, sizeof(password));

    source = fopen(name, "rb");

    if (source == NULL)
    {
        printf("Error: Could not open file.\n");
        return;
    }

    if (fgets(header, sizeof(header), source) == NULL ||
        sscanf(header, "XENC %lu", &savedCode) != 1)
    {
        printf("Error: File is damaged.\n");
        fclose(source);
        return;
    }

    if (strlen(password) == 0 || passwordCode(password) != savedCode)
    {
        printf("Wrong password!\n");
        fclose(source);
        return;
    }

    target = fopen(TEMP_FILE, "wb");

    if (target == NULL)
    {
        printf("Error: Could not create file.\n");
        fclose(source);
        return;
    }

    xorCopy(source, target, password);

    failed = ferror(source) || ferror(target);
    fclose(source);

    if (fclose(target) != 0 || failed)
    {
        printf("Error: Decryption failed. File was not changed.\n");
        remove(TEMP_FILE);
        return;
    }

    if (replaceFile(name))
    {
        printf("File decrypted successfully!\n");
    }
}

void createFile(char name[])
{
    char line[500], answer[10];
    FILE *file;

    if (fileExists(name))
    {
        input("File already exists. Overwrite? (y/n): ", answer, sizeof(answer));

        if (strcmp(answer, "y") != 0 && strcmp(answer, "Y") != 0)
        {
            printf("Cancelled.\n");
            return;
        }
    }

    file = fopen(name, "w");

    if (file == NULL)
    {
        printf("Error: Could not create file.\n");
        return;
    }

    printf("Write your text. Type exit on a new line to save.\n");

    while (input("", line, sizeof(line)) && strcmp(line, "exit") != 0)
    {
        fprintf(file, "%s\n", line);
    }

    fclose(file);
    printf("File saved successfully!\n");
}

void viewFile(char name[])
{
    int ch;
    FILE *file;

    if (isEncrypted(name))
    {
        printf("File is encrypted. Decrypt it first.\n");
        return;
    }

    file = fopen(name, "r");

    if (file == NULL)
    {
        printf("File not found.\n");
        return;
    }

    printf("\n----- FILE CONTENT -----\n");

    while ((ch = fgetc(file)) != EOF)
    {
        putchar(ch);
    }

    printf("\n------------------------\n");
    fclose(file);
}

void fileInformation(char name[])
{
    long size;
    FILE *file = fopen(name, "rb");

    if (file == NULL)
    {
        printf("File not found.\n");
        return;
    }

    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fclose(file);

    printf("File name: %s\n", name);
    printf("File size: %ld bytes\n", size);
    printf("Status: %s\n", isEncrypted(name) ? "Encrypted" : "Not encrypted");
}

void renameFile(char name[])
{
    char newName[100];

    if (!fileExists(name))
    {
        printf("File not found.\n");
        return;
    }

    input("Enter new file name: ", newName, sizeof(newName));

    if (strlen(newName) == 0 || fileExists(newName))
    {
        printf("Name is empty or already used.\n");
        return;
    }

    if (rename(name, newName) == 0)
    {
        printf("File renamed successfully!\n");
    }
    else
    {
        printf("Error: Could not rename file.\n");
    }
}

void deleteFile(char name[])
{
    char answer[10];

    if (!fileExists(name))
    {
        printf("File not found.\n");
        return;
    }

    input("Are you sure? (y/n): ", answer, sizeof(answer));

    if (strcmp(answer, "y") != 0 && strcmp(answer, "Y") != 0)
    {
        printf("Delete cancelled.\n");
    }
    else if (remove(name) == 0)
    {
        printf("File deleted successfully!\n");
    }
    else
    {
        printf("Error: Could not delete file.\n");
    }
}

int main(void)
{
    char choice[10];
    char name[100];

    while (1)
    {
        printf("\n===== FILE SECURITY SYSTEM =====\n");
        printf("1. Create file\n");
        printf("2. Encrypt file\n");
        printf("3. Decrypt file\n");
        printf("4. View file\n");
        printf("5. File information\n");
        printf("6. Rename file\n");
        printf("7. Delete file\n");
        printf("8. Exit\n");

        if (!input("Enter choice (1-8): ", choice, sizeof(choice)) ||
            strcmp(choice, "8") == 0)
        {
            break;
        }

        if (strlen(choice) != 1 || choice[0] < '1' || choice[0] > '7')
        {
            printf("Invalid choice.\n");
            continue;
        }

        input("Enter file name (e.g. notes.txt): ", name, sizeof(name));

        if (strlen(name) == 0 || strcmp(name, TEMP_FILE) == 0)
        {
            printf("Invalid file name.\n");
            continue;
        }

        switch (choice[0])
        {
            case '1': createFile(name);      break;
            case '2': encryptFile(name);     break;
            case '3': decryptFile(name);     break;
            case '4': viewFile(name);        break;
            case '5': fileInformation(name); break;
            case '6': renameFile(name);      break;
            case '7': deleteFile(name);      break;
        }
    }

    printf("Goodbye!\n");
    return 0;
}

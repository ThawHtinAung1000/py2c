
#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "token.h"

static char *read_file(const char *filename)
{
    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        perror("Cannot open source file");
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long size = ftell(file);

    if (size < 0) {
        fclose(file);
        return NULL;
    }

    rewind(file);

    char *buffer = malloc((size_t)size + 1);

    if (buffer == NULL) {
        fclose(file);
        return NULL;
    }

    size_t bytes_read = fread(
        buffer,
        1,
        (size_t)size,
        file
    );

    if (bytes_read != (size_t)size) {
        free(buffer);
        fclose(file);
        return NULL;
    }

    buffer[bytes_read] = '\0';

    fclose(file);

    return buffer;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(
            stderr,
            "Usage: %s <python-file>\n",
            argv[0]
        );

        return EXIT_FAILURE;
    }

    char *source = read_file(argv[1]);

    if (source == NULL) {
        fprintf(stderr, "Failed to read source file\n");
        return EXIT_FAILURE;
    }

    Lexer lexer;

    lexer_init(&lexer, source);

    printf("%-5s %-7s %-18s %s\n",
           "LINE",
           "COLUMN",
           "TOKEN",
           "LEXEME");

    printf("------------------------------------------\n");

    int status = EXIT_SUCCESS;

    while (1) {
        Token token = lexer_next_token(&lexer);

        token_print(token);

        if (token.type == TOKEN_ERROR) {
            status = EXIT_FAILURE;
            break;
        }

        if (token.type == TOKEN_EOF)
            break;
    }

    free(source);

    return status;
}

#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "token.h"
#include "ast.h"
#include "parser.h"
#include "semantic.h"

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

        fprintf(stderr, "Failed to read source\n");

        return EXIT_FAILURE;
    }

    /* Stage 1: Lexical Analysis */

    Lexer lexer;

    lexer_init(&lexer, source);

    /* Stage 2: Syntax Analysis */

    Parser parser;

    parser_init(&parser, &lexer);

    ASTNode *program = parser_parse(&parser);

    if (program == NULL || parser.had_error) {

        fprintf(stderr, "Syntax analysis failed\n");

        parser_destroy(&parser);
        free(source);

        return EXIT_FAILURE;
    }

    printf("Syntax analysis successful.\n");

    /* Stage 3: Semantic Analysis */

    SemanticAnalyzer semantic;

    semantic_init(&semantic);

    bool success = semantic_analyze(
        &semantic,
        program
    );

    if (!success) {

        fprintf(
            stderr,
            "Semantic analysis failed: %d error(s)\n",
            semantic.error_count
        );

        semantic_destroy(&semantic);
        parser_destroy(&parser);
        free(source);

        return EXIT_FAILURE;
    }

    printf("Semantic analysis successful.\n");

    printf("\nAnnotated Abstract Syntax Tree\n");
    printf("==============================\n");

    ast_print(program, 0);

    printf("\nGlobal Symbol Table\n");
    printf("===================\n");

    symbol_table_print(&semantic.symbols);

    /* Release all resources */

    semantic_destroy(&semantic);

    parser_destroy(&parser);

    free(source);

    return EXIT_SUCCESS;
}

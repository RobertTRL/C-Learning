#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXWORD 1024
#define WORD    256          /* token type, outside the range of char */

struct node {
    char* word;
    struct node* left, * right;
};

static char *keywords[] = {
    "_Alignas", "_Alignof", "_Atomic", "_BitInt", "_Bool", "_Complex",
    "_Decimal128", "_Decimal32", "_Decimal64", "_Generic", "_Imaginary",
    "_Noreturn", "_Static_assert", "_Thread_local",
    "alignas", "alignof", "auto", "bool", "break", "case", "char", "const",
    "constexpr", "continue", "default", "do", "double", "else", "enum",
    "extern", "false", "float", "for", "goto", "if", "inline", "int",
    "long", "nullptr", "register", "restrict", "return", "short", "signed",
    "sizeof", "static", "static_assert", "struct", "switch",
    "thread_local", "true", "typedef", "typeof", "typeof_unqual", "union",
    "unsigned", "void", "volatile", "while"
};

static FILE* in;

static int compare_keyword(const void* key, const void* elem)
{
    return strcmp(key, *(const char* const*)elem);
}

static int is_keyword(const char* word)
{
    return bsearch(word, keywords, sizeof keywords / sizeof keywords[0],
        sizeof keywords[0], compare_keyword) != NULL;
}

/* called after reading '/'; skips a comment if one starts here */
static int skip_comment(void)
{
    int c = getc(in), prev = 0;

    if (c == '/') {
        while ((c = getc(in)) != EOF && c != '\n')
            ;
        ungetc(c, in);
        return 1;
    }
    if (c == '*') {
        while ((c = getc(in)) != EOF && !(prev == '*' && c == '/'))
            prev = c;
        return 1;
    }
    ungetc(c, in);
    return 0;
}

/* skips the rest of a string or character constant */
static void skip_literal(int quote)
{
    int c;

    while ((c = getc(in)) != EOF && c != quote) {
        if (c == '\\')
            getc(in);
        else if (c == '\n') {       /* unterminated */
            ungetc(c, in);
            return;
        }
    }
}

/* skips a preprocessor line, including any continuation lines */
static void skip_directive(void)
{
    int c;

    while ((c = getc(in)) != EOF && c != '\n') {
        if (c == '\\')
            getc(in);
        else if (c == '/')
            skip_comment();
        else if (c == '"' || c == '\'')
            skip_literal(c);
    }
}

/*
 * Returns WORD (with the text in word), or the next significant
 * character, or EOF. Comments and directives are never returned.
 */
static int next_token(char* word)
{
    static int line_start = 1;
    int c;

    while ((c = getc(in)) != EOF) {
        if (c == '\n') {
            line_start = 1;
            continue;
        }
        if (isspace(c))
            continue;
        if (c == '/' && skip_comment())
            continue;
        if (c == '#' && line_start) {
            skip_directive();
            continue;
        }
        line_start = 0;

        if (c == '"' || c == '\'') {
            skip_literal(c);
            return c;
        }
        if (isdigit(c)) {           /* so 0xFF or 10UL yield no names */
            while (isalnum(c = getc(in)) || c == '_' || c == '.' || c == '\'')
                ;
            ungetc(c, in);
            return '0';
        }
        if (isalpha(c) || c == '_') {
            size_t len = 0;

            do {
                if (len < MAXWORD - 1)
                    word[len++] = c;
                c = getc(in);
            } while (isalnum(c) || c == '_');
            word[len] = '\0';
            ungetc(c, in);

            /* L"...", u8"..." and so on: the prefix is not a name */
            if ((c == '"' || c == '\'') &&
                (!strcmp(word, "L") || !strcmp(word, "u") ||
                    !strcmp(word, "U") || !strcmp(word, "u8")))
                continue;
            return WORD;
        }
        return c;
    }
    return EOF;
}

/* adds word to the binary search tree, ignoring duplicates */
static struct node* add(struct node* p, const char* word)
{
    int cond;

    if (p == NULL) {
        p = malloc(sizeof * p);
        if (p == NULL || (p->word = malloc(strlen(word) + 1)) == NULL) {
            fprintf(stderr, "vargroups: out of memory\n");
            exit(EXIT_FAILURE);
        }
        strcpy(p->word, word);
        p->left = p->right = NULL;
    }
    else if ((cond = strcmp(word, p->word)) < 0)
        p->left = add(p->left, word);
    else if (cond > 0)
        p->right = add(p->right, word);
    return p;
}

/*
 * An in-order walk visits names alphabetically, so names sharing a
 * prefix are next to each other. Comparing with the previous name is
 * enough to find the groups.
 */
static void print_groups(const struct node* p, size_t n)
{
    static const char* prev = NULL;
    static int in_group = 0, groups = 0;

    if (p == NULL)
        return;
    print_groups(p->left, n);

    if (prev != NULL && strncmp(prev, p->word, n) == 0) {
        if (!in_group) {
            if (groups++ > 0)
                putchar('\n');
            puts(prev);
            in_group = 1;
        }
        puts(p->word);
    }
    else
        in_group = 0;
    prev = p->word;

    print_groups(p->right, n);
}

static void usage(void)
{
    fprintf(stderr, "usage: vargroups [-n length] [file.c]\n");
    exit(EXIT_FAILURE);
}

int main(int argc, char* argv[])
{
    char word[MAXWORD], pending[MAXWORD] = "";
    struct node* root = NULL;
    long n = 6;
    int i = 1, t;

    if (i < argc && strcmp(argv[i], "-n") == 0) {
        char* end;

        if (++i >= argc)
            usage();
        n = strtol(argv[i], &end, 10);
        if (end == argv[i] || *end != '\0' || n <= 0)
            usage();
        i++;
    }
    if (argc - i > 1)
        usage();

    in = stdin;
    if (i < argc && (in = fopen(argv[i], "r")) == NULL) {
        perror(argv[i]);
        return EXIT_FAILURE;
    }

    /* hold each name until we see whether '(' follows it */
    while ((t = next_token(word)) != EOF) {
        if (pending[0] != '\0' && t != '(')
            root = add(root, pending);
        pending[0] = '\0';
        if (t == WORD && !is_keyword(word))
            strcpy(pending, word);
    }
    if (pending[0] != '\0')
        root = add(root, pending);

    print_groups(root, (size_t)n);

    if (in != stdin)
        fclose(in);
    return EXIT_SUCCESS;       /* the OS reclaims the tree */
}
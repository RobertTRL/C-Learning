#include <stdio.h>
#include <ctype.h>
#include <string.h>

/* opening quote already read: skip to the matching one */
void skip_quoted(int quote)
{
    int c;

    while ((c = getch()) != EOF && c != quote && c != '\n')
        if (c == '\\')
            getch();            /* skip the escaped character */
    if (c == '\n')
        ungetch(c);             /* unterminated: stop at end of line */
}

/* '/' already read: if a comment follows, skip it and return 1 */
int skip_comment(void)
{
    int c = getch(), prev = 0;

    if (c == '*') {
        while ((c = getch()) != EOF && !(prev == '*' && c == '/'))
            prev = c;
    }
    else if (c == '/') {
        while ((c = getch()) != EOF && c != '\n')
            ;
        ungetch(c);
    }
    else {
        ungetch(c);
        return 0;
    }
    return 1;
}

/* '#' already read: skip the whole preprocessor line */
void skip_directive(void)
{
    int c;

    while ((c = getch()) != EOF && c != '\n') {
        if (c == '\\')
            getch();            /* includes a continued line */
        else if (c == '"' || c == '\'')
            skip_quoted(c);
        else if (c == '/')
            skip_comment();
    }
}

int getword(char* word, int lim)
{
    int c;
    char* w = word;

    for (;;) {                  /* skip everything we should ignore */
        while (isspace(c = getch()))
            ;
        if (c == '"' || c == '\'')
            skip_quoted(c);
        else if (c == '#')
            skip_directive();
        else if (!(c == '/' && skip_comment()))
            break;              /* a real token starts here */
    }

    if (c != EOF)
        *w++ = c;
    if (!isalpha(c) && c != '_') {
        *w = '\0';
        return c;
    }
    for (; --lim > 1; w++) {
        c = getch();
        if (!isalnum(c) && c != '_') {
            ungetch(c);
            break;
        }
        *w = c;
    }
    *w = '\0';
    return word[0];
}
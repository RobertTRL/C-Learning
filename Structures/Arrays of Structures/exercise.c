#include <stdio.h>
#include <ctype.h>
#include <string.h>

int getword(char* word, int lim) {

	int c, nextc, getch(void);
	void ungetch(int);
	char* w = word;

	while (isspace(c = getch()))
		;
	
	if (c != EOF)
		*w++ = c;
	
	//if (c == '/' && ((nextc = getch()) == '*')) {

	//}

	//if (!isalpha(c) || c != '"' || c != '#') {
	//	*w = '\0';
	//	return c;
	//}

	for (; --lim > 0; w++)
		if (!isalnum(*w = getch()) || *w != '_') {
			ungetch(*w);
			break;
		}
	*w = '\0';
	return word[0];
}
#ifndef _ERROR_H_
#define _ERROR_H_

typedef enum { LexicalError, SyntaxError, SemanticError } ErrorKind;

// linha 0 quer dizer fim do arquivo
void reportError(ErrorKind kind, int line, const char *format, ...);
void syntaxError(const char *message);
void printErrorSummary(void);

#endif

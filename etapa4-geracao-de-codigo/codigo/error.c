#include <stdarg.h>
#include "globals.h"
#include "error.h"

static const char *kindName[] = { "lexico", "sintatico", "semantico" };

int nerrors = 0;

void reportError(ErrorKind kind, int line, const char *format, ...)
{
    va_list args;

    nerrors++;
    if (line > 0)
        fprintf(listing, "Erro %s na linha %d: ", kindName[kind], line);
    else
        fprintf(listing, "Erro %s no fim do arquivo: ", kindName[kind]);
    va_start(args, format);
    vfprintf(listing, format, args);
    va_end(args);
    fprintf(listing, "\n");
}

void printErrorSummary(void)
{
    fprintf(listing, "\nCodigo invalido, erros: %d\n", nerrors);
}

static char text[300];

static void append(const char *format, ...)
{
    size_t len = strlen(text);
    va_list args;

    va_start(args, format);
    vsnprintf(text + len, sizeof text - len, format, args);
    va_end(args);
}

// o nome do fim de arquivo muda com a versao do Bison
static int isEndfile(const char *s, size_t len)
{
    return (len == 4 && strncmp(s, "$end", 4) == 0) ||
           (len == 11 && strncmp(s, "end of file", 11) == 0);
}

// alguns nomes ja vem entre aspas na mensagem do Bison
static void appendTokenName(const char *s, size_t len)
{
    if (len >= 2 && s[0] == '"' && s[len - 1] == '"') {
        s++;
        len -= 2;
    }
    if (isEndfile(s, len))
        append("fim do arquivo");
    else if (len == 13 && strncmp(s, "identificador", 13) == 0)
        append("identificador");
    else if (len == 6 && strncmp(s, "numero", 6) == 0)
        append("numero");
    else
        append("\"%.*s\"", (int) len, s);
}

// traduz "syntax error, unexpected X, expecting A or B or C"
void syntaxError(const char *message)
{
    static const char UNEXPECTED[] = "syntax error, unexpected ";
    static const char EXPECTING[] = ", expecting ";
    static const char OR[] = " or ";
    const char *found, *expected, *item;
    size_t foundLen;
    int atEnd;

    if (strncmp(message, UNEXPECTED, sizeof UNEXPECTED - 1) != 0) {
        reportError(SyntaxError, lineno, "%s", message);
        return;
    }

    found = message + sizeof UNEXPECTED - 1;
    expected = strstr(found, EXPECTING);
    foundLen = expected ? (size_t) (expected - found) : strlen(found);
    atEnd = isEndfile(found, foundLen);
    text[0] = '\0';

    if (expected == NULL) {
        if (atEnd)
            append("o codigo termina antes da hora");
        else {
            appendTokenName(found, foundLen);
            append(" inesperado");
        }
    } else {
        append("esperado ");
        item = expected + sizeof EXPECTING - 1;
        for (;;) {
            const char *next = strstr(item, OR);

            appendTokenName(item, next ? (size_t) (next - item) : strlen(item));
            if (next == NULL)
                break;
            item = next + sizeof OR - 1;
            append(strstr(item, OR) ? ", " : " ou ");
        }
        if (!atEnd) {
            append(" antes de ");
            appendTokenName(found, foundLen);
        }
    }
    reportError(SyntaxError, atEnd ? 0 : lineno, "%s", text);
}

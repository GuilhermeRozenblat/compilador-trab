#include "globals.h"
#include "util.h"
#include "scan.h"
#include "parse.h"
#include "error.h"
#include "analyze.h"
#include "cgen.h"

#define TOPO  "************************************************************\n"
#define LINHA "____________________________________________________________\n"

FILE *source;
FILE *listing;
FILE *code;
int lineno = 1;

int EchoSource = FALSE;
int TraceScan = FALSE;
int TraceParse = FALSE;

// do Flex
void yyrestart(FILE *file);

// troca a extensao do fonte por .txt
static char *codeName(const char *pgm)
{
    char *name = allocate(strlen(pgm) + 5);
    char *dot;

    strcpy(name, pgm);
    dot = strrchr(name, '.');
    if (dot != NULL && strchr(dot, '/') == NULL)
        *dot = '\0';
    strcat(name, ".txt");
    return name;
}

int main(int argc, char *argv[])
{
    char *pgm = NULL, *codefile = NULL;
    const char *reason = NULL;
    TreeNode *syntaxTree;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--passos") == 0)
            EchoSource = TraceScan = TraceParse = TRUE;
        else if (pgm == NULL)
            pgm = argv[i];
        else
            codefile = argv[i];
    }
    if (pgm == NULL) {
        fprintf(stderr, "uso: %s [--passos] arquivo.cm [saida.txt]\n", argv[0]);
        return 2;
    }
    if (codefile == NULL)
        codefile = codeName(pgm);
    if (strcmp(codefile, pgm) == 0) {
        fprintf(stderr, "o arquivo de saida nao pode ser o proprio fonte\n");
        return 2;
    }
    source = fopen(pgm, "r");
    if (source == NULL) {
        fprintf(stderr, "nao foi possivel abrir %s\n", pgm);
        return 2;
    }
    listing = stdout;

    if (EchoSource) {
        fprintf(listing, TOPO "Arquivo: %s\n" TOPO "\nCodigo fonte:\n", pgm);
        printSource();
    }

    // lista os tokens e volta ao inicio do arquivo para o parser
    if (TraceScan) {
        fprintf(listing, "\n" TOPO "Etapa 1: analise lexica\n" TOPO "\nTokens:\n");
        while (getToken() != ENDFILE)
            ;
        rewind(source);
        yyrestart(source);
        lineno = 1;
        nerrors = 0;
        TraceScan = FALSE;
    }

    if (TraceParse)
        fprintf(listing, "\n" TOPO "Etapa 2: analise sintatica\n" TOPO "\nPassos:\n  %5s  %-58s  %s\n" LINHA,
                "Passo", "Acao", "Pilha");
    syntaxTree = parse();
    fclose(source);
    if (TraceParse && syntaxTree != NULL)
        printStep("aceita");

    // daqui em diante so roda se nao houve erro antes
    if (nerrors == 0) {
        if (TraceParse)
            fprintf(listing, "\n" TOPO "Etapa 3: analise semantica\n" TOPO "\n");
        analyze(syntaxTree);
        if (TraceParse && nerrors == 0)
            fprintf(listing, "Nenhum erro semantico\n");
    }
    if (nerrors == 0) {
        code = fopen(codefile, "w");
        if (code == NULL) {
            fprintf(stderr, "nao foi possivel criar %s\n", codefile);
            return 2;
        }
        reason = codeGen(syntaxTree);
        fclose(code);
        if (reason != NULL)
            remove(codefile);
        if (TraceParse) {
            fprintf(listing, "\n" TOPO "Etapa 4: geracao de codigo\n" TOPO "\n");
            if (reason != NULL)
                fprintf(listing, "Codigo MIPS nao gerado: %s\n", reason);
            else {
                source = fopen(codefile, "r");
                if (source != NULL) {
                    printSource();
                    fclose(source);
                }
            }
        }
    }
    if (TraceParse)
        fprintf(listing, "\n" TOPO "Resultado\n" TOPO);

    if (nerrors > 0) {
        printErrorSummary();
        return 1;
    }
    fprintf(listing, "%sCodigo valido\n\nArvore sintatica:\n", TraceParse ? "\n" : "");
    printTree(syntaxTree);
    if (reason != NULL)
        fprintf(listing, "\nCodigo MIPS nao gerado: %s\n", reason);
    else
        fprintf(listing, "\nCodigo MIPS gravado em %s\n", codefile);
    return 0;
}

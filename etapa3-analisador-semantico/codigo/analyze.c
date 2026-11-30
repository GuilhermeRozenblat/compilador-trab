#include <stdarg.h>
#include "globals.h"
#include "util.h"
#include "symtab.h"
#include "analyze.h"

// o corpo da funcao divide o escopo com os parametros
static TreeNode *funBody;

static void semanticError(TreeNode *t, const char *format, ...)
{
    va_list args;

    fprintf(listing, "Erro semantico na linha %d: ", t->lineno);
    va_start(args, format);
    vfprintf(listing, format, args);
    va_end(args);
    fprintf(listing, "\n");
    nerrors++;
}

static int isArray(TreeNode *decl)
{
    return decl->kind == ArrayK || decl->kind == ArrayParamK;
}

// roda antes dos filhos
static void insertNode(TreeNode *t)
{
    switch (t->kind) {
    case FunK:
        st_insert(t->name, t);
        st_enter();
        funBody = t->child[1];
        break;
    case CompoundK:
        if (t != funBody)
            st_enter();
        break;
    case VarK:
    case ArrayK:
    case ParamK:
    case ArrayParamK:
        if (t->type == Void)
            semanticError(t, "variavel \"%s\" declarada como void", t->name);
        if (!st_insert(t->name, t))
            semanticError(t, "variavel \"%s\" ja declarada neste escopo", t->name);
        break;
    default:
        break;
    }
}

// roda depois dos filhos, com o tipo deles ja calculado
static void checkNode(TreeNode *t)
{
    TreeNode *decl;

    switch (t->kind) {
    case FunK:
        st_exit();
        break;
    case CompoundK:
        if (t != funBody)
            st_exit();
        break;
    case ConstK:
        t->type = Integer;
        break;
    case IdK:
        decl = st_lookup(t->name);
        t->type = Integer;
        if (decl == NULL)
            semanticError(t, "variavel \"%s\" nao declarada", t->name);
        else if (isArray(decl))
            t->type = IntArray;
        break;
    case IndexK:
        decl = st_lookup(t->name);
        t->type = Integer;
        if (decl == NULL)
            semanticError(t, "variavel \"%s\" nao declarada", t->name);
        else if (!isArray(decl))
            semanticError(t, "\"%s\" nao e vetor", t->name);
        if (t->child[0]->type != Integer)
            semanticError(t, "indice de \"%s\" nao e inteiro", t->name);
        break;
    case CallK:
        decl = st_lookup(t->name);
        t->type = Integer;
        if (decl == NULL)
            semanticError(t, "funcao \"%s\" nao declarada", t->name);
        else
            t->type = decl->type;
        break;
    case OpK:
        if (t->child[0]->type != Integer || t->child[1]->type != Integer)
            semanticError(t, "operando de \"%s\" nao e inteiro", t->name);
        t->type = Integer;
        break;
    case AssignK:
        if (t->child[0]->type != Integer)
            semanticError(t, "lado esquerdo da atribuicao nao e inteiro");
        else if (t->child[1]->type != Integer)
            semanticError(t, "valor atribuido nao e inteiro");
        t->type = Integer;
        break;
    case IfK:
    case WhileK:
        if (t->child[0]->type != Integer)
            semanticError(t->child[0], "condicao do %s nao e inteira", t->kind == IfK ? "if" : "while");
        break;
    default:
        break;
    }
}

static void traverse(TreeNode *t)
{
    int i;

    for (; t != NULL; t = t->sibling) {
        insertNode(t);
        for (i = 0; i < MAXCHILDREN; i++)
            traverse(t->child[i]);
        checkNode(t);
    }
}

void analyze(TreeNode *syntaxTree)
{
    // funcoes predefinidas do C-Minus
    st_insert("input", newDeclNode(FunK, Integer, "input"));
    st_insert("output", newDeclNode(FunK, Void, "output"));
    traverse(syntaxTree);
}

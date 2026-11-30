#include <stdarg.h>
#include "globals.h"
#include "cgen.h"

#define MAXVARS 8       // $s0 a $s7
#define MAXTEMP 8       // $t0 a $t8, o $t9 fica para a pilha

static const struct {
    const char *op;
    const char *code;
} opCode[] = {
    { "+", "add" }, { "-", "sub" }, { "*", "mul" }, { "/", "div" },
    { "<", "slt" }, { "<=", "sle" }, { ">", "sgt" }, { ">=", "sge" },
    { "==", "seq" }, { "!=", "sne" }
};

static int nlabels = 0;
static char reason[120];

static void cGen(TreeNode *t);

static void emit(const char *format, ...)
{
    va_list args;

    fprintf(code, "    ");
    va_start(args, format);
    vfprintf(code, format, args);
    va_end(args);
    fprintf(code, "\n");
}

// guarda so o primeiro motivo
static void notSupported(const char *format, ...)
{
    va_list args;

    if (reason[0] != '\0')
        return;
    va_start(args, format);
    vsnprintf(reason, sizeof reason, format, args);
    va_end(args);
}

static void genOp(const char *op, int dest, int left, int right)
{
    int i = 0;

    while (strcmp(opCode[i].op, op) != 0)
        i++;
    emit("%s $t%d, $t%d, $t%d", opCode[i].code, dest, left, right);
}

// o resultado fica em $t<r>
static void genExp(TreeNode *t, int r)
{
    switch (t->kind) {
    case ConstK:
        emit("li $t%d, %d", r, t->val);
        break;
    case IdK:
        emit("move $t%d, $s%d", r, t->reg);
        break;
    case AssignK:
        if (t->child[0]->kind != IdK) {
            notSupported("linha %d: vetor \"%s\" nao e traduzido", t->lineno, t->child[0]->name);
            break;
        }
        genExp(t->child[1], r);
        emit("move $s%d, $t%d", t->child[0]->reg, r);
        break;
    case OpK:
        genExp(t->child[0], r);
        if (r < MAXTEMP) {
            genExp(t->child[1], r + 1);
            genOp(t->name, r, r, r + 1);
        } else {
            // acabaram os temporarios, o esquerdo vai para a pilha
            emit("addi $sp, $sp, -4");
            emit("sw $t%d, 0($sp)", r);
            genExp(t->child[1], r);
            emit("lw $t9, 0($sp)");
            emit("addi $sp, $sp, 4");
            genOp(t->name, r, 9, r);
        }
        break;
    case CallK:
        if (strcmp(t->name, "input") == 0) {
            emit("li $v0, 5");
            emit("syscall");
            emit("move $t%d, $v0", r);
        } else if (strcmp(t->name, "output") == 0 && t->child[0] != NULL) {
            genExp(t->child[0], r);
            emit("move $a0, $t%d", r);
            emit("li $v0, 1");
            emit("syscall");
            emit("la $a0, nl");
            emit("li $v0, 4");
            emit("syscall");
        } else
            notSupported("linha %d: chamada de \"%s\" nao e traduzida", t->lineno, t->name);
        break;
    default:
        notSupported("linha %d: vetor \"%s\" nao e traduzido", t->lineno, t->name);
        break;
    }
}

static void genStmt(TreeNode *t)
{
    int n;

    switch (t->kind) {
    case VarK:
        if (t->reg >= MAXVARS)
            notSupported("linha %d: mais de %d variaveis", t->lineno, MAXVARS);
        break;
    case ArrayK:
        notSupported("linha %d: vetor \"%s\" nao e traduzido", t->lineno, t->name);
        break;
    case CompoundK:
        cGen(t->child[0]);
        cGen(t->child[1]);
        break;
    case IfK:
        n = ++nlabels;
        genExp(t->child[0], 0);
        emit("beq $t0, $zero, L_ELSE%d", n);
        cGen(t->child[1]);
        emit("j L_FIM%d", n);
        fprintf(code, "L_ELSE%d:\n", n);
        cGen(t->child[2]);
        fprintf(code, "L_FIM%d:\n", n);
        break;
    case WhileK:
        n = ++nlabels;
        fprintf(code, "L_INICIO%d:\n", n);
        genExp(t->child[0], 0);
        emit("beq $t0, $zero, L_FIM%d", n);
        cGen(t->child[1]);
        emit("j L_INICIO%d", n);
        fprintf(code, "L_FIM%d:\n", n);
        break;
    case ReturnK:
        emit("li $v0, 10");
        emit("syscall");
        break;
    case EmptyK:
        break;
    default:
        genExp(t, 0);
        break;
    }
}

static void cGen(TreeNode *t)
{
    for (; t != NULL; t = t->sibling)
        genStmt(t);
}

const char *codeGen(TreeNode *syntaxTree)
{
    TreeNode *t;

    fprintf(code, "    .data\nnl: .asciiz \"\\n\"\n    .text\n    .globl main\nmain:\n");
    for (t = syntaxTree; t != NULL; t = t->sibling) {
        if (t->kind != FunK)
            genStmt(t);
        else if (strcmp(t->name, "main") == 0)
            cGen(t->child[1]);
        else
            notSupported("funcao \"%s\" nao e traduzida, so a main", t->name);
    }
    emit("li $v0, 10");
    emit("syscall");
    return reason[0] != '\0' ? reason : NULL;
}

#include "globals.h"
#include "util.h"
#include "symtab.h"

#define SIZE 211
#define SHIFT 4

typedef struct BucketListRec {
    const char *name;
    TreeNode *decl;
    int scope;
    struct BucketListRec *next;
} *BucketList;

static BucketList hashTable[SIZE];

static int scope = 0;      // 0 e o global

static int hash(const char *key)
{
    int temp = 0;
    int i = 0;

    while (key[i] != '\0') {
        temp = ((temp << SHIFT) + key[i]) % SIZE;
        ++i;
    }
    return temp;
}

void st_enter(void)
{
    scope++;
}

// tira do comeco das listas o que e do escopo que fechou
void st_exit(void)
{
    int i;

    for (i = 0; i < SIZE; i++)
        while (hashTable[i] != NULL && hashTable[i]->scope == scope)
            hashTable[i] = hashTable[i]->next;
    scope--;
}

static BucketList find(const char *name)
{
    BucketList l = hashTable[hash(name)];

    while (l != NULL && strcmp(name, l->name) != 0)
        l = l->next;
    return l;
}

int st_insert(const char *name, TreeNode *decl)
{
    int h = hash(name);
    BucketList l = find(name);

    if (l != NULL && l->scope == scope)
        return FALSE;
    l = allocate(sizeof(struct BucketListRec));
    l->name = name;
    l->decl = decl;
    l->scope = scope;
    l->next = hashTable[h];
    hashTable[h] = l;
    return TRUE;
}

TreeNode *st_lookup(const char *name)
{
    BucketList l = find(name);

    return l == NULL ? NULL : l->decl;
}

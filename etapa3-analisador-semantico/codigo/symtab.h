#ifndef _SYMTAB_H_
#define _SYMTAB_H_

void st_enter(void);
void st_exit(void);
int st_insert(const char *name, TreeNode *decl);    // FALSE se ja existe no escopo
TreeNode *st_lookup(const char *name);

#endif

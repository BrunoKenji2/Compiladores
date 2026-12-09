#ifndef _GLOBALS_H_
#define _GLOBALS_H_

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#ifndef YYPARSER
#include "parser.tab.h"
#endif

typedef int TokenType;

extern FILE* source_file;
extern int lineno;

#define MAXCHILDREN 3

typedef enum {StmtK, ExpK} NodeKind;
typedef enum {IfK,WhileK,AssignK,ReturnK,CallK,VarK,VetK,FuncaoK} StmtKind;
typedef enum {OpK,ConstK,IdK,TypeK,VarIdK,VetIdK} ExpKind;
typedef enum {Void, Integer,Bool}ExpType;

typedef struct treeNode{
    struct treeNode* filho[MAXCHILDREN];
    struct treeNode* irmao;
    int lineno;
    char* escopo;
    NodeKind nodeKind;
    union{StmtKind stmt; ExpKind exp;} kind;
    union{TokenType op; int val; char* nome;} attr;
    ExpType type;
}TreeNode;


#endif
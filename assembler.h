#ifndef _ASSEMBLER_H_
#define _ASSEMBLER_H_

#include <stdio.h>
#include "globals.h"
#include "intermediario.h"

typedef enum {
    ADD,
    ADDI,
    SUBB,
    SUBI,
    MULT,
    MULTI,
    DIVV,
    DIVI,
    AND,
    ANDI,
    OR,
    ORI,
    SLT,
    SGT,
    SLET,
    SGET,
    SET,
    SDT,
    SGTI,
    SLETI,
    SGETI,
    SETI,
    SDTI,
    SLL,
    SRL,
    SLTI,
    MOD,
    JR,
    MODI,
    BLTZ,
    BGTZ,
    BEQZ,
    BEQ,
    BNE,
    LW,
    SW,
    JUMP,
    JAL,
    HALT,
    NOP,
    INPUT,
    OUTPUT,
    LUI,
    LCD,        // LCD: frase imm, numero rs (builtin mostrarLcd)
    LHD,        // rt <- hd[rs+imm]   (builtin lerHD)
    SWI,        // iram[rs+imm] <- rt (builtin escreveInstr)
    SECAO,      // secao <- rs        (builtin definirSecao)
    JALR,       // $ra <- pc+1; pc <- rs (builtin executar(variavel))
    MFC0,       // rt <- EPC (imm 0) ou CAUSA (imm 1) (builtins lerEPC, lerCausa)
    QUANTUM     // quantum <- rs      (builtin definirQuantum)
}instrucao;

typedef enum {
    $zero,$t0,$t1, $t2, $t3, $t4, $t5, $t6, $t7, $t8, $t9, 
    $t10, $t11, $t12, $t13, $t14, $t15, $t16, $t17, $t18, 
    $t19, $t20, $t21, $t22, $t23, $t24, $t25, $aux, $rf, 
    $fp, $sp, $ra
}registradores;

typedef struct noInstrucao{
    instrucao inst;
    registradores reg1; //rs
    registradores reg2; //rt
    registradores reg3; //rd
    char * imediato;
    char * endereco;
    int tipo;
    struct noInstrucao *prox;
} NoInstrucao;

typedef struct NoLabel{
    int linha;
    char* nome;
    struct NoLabel * prox; 
}noLabel;

typedef struct variavel{
    char* nome;
    int posMemoria; //posicao da varival na memoria bruta
    int posicaoMemEscopo; //posicao da varivel em relacao ao fp
    struct variavel * prox;
}variavel;

typedef struct escopos{
    char* nome;
    variavel * variaveis;
    struct escopos * prox;
    int mem; // quantidade de mem alocada naquele escopo
}escopos;

NoInstrucao * geraAssembly(Quad * q);
void insereInstJ(instrucao inst, char * label);
void insereInstR(instrucao inst, registradores reg1, registradores reg2, registradores reg3);
void insereInstI(instrucao isnt, registradores reg1, registradores reg2, char* imediato);
void insereInstIO(instrucao inst, registradores reg);
registradores pegaRegistrador(char * reg);
void imprimeInstrucoes();
void criaLabel(char* label);
int pegaLinhaLabel(char * label);
void insereVar(char * nomeVar,char * nomeEscopo, int posMemoria, int mem);
void imprimeLabel();
#endif
#include "assembler.h"
#include <string.h>
#include <ctype.h>
#include "pilha.h"
#include <stdlib.h>


/*
    inst tipo 0 = jump
    SW => SW(REGBASE, REGDATA, IMEDIATO)
    LW => LW(REGBASE, REGDEST, IMEDIATO)
    para o futuro remover tudo relacioando ao sp -> varivel nao o registrador
*/

NoInstrucao * primeiraInstrucao = NULL;
NoInstrucao * ultimaInstrucao = NULL;
int numLinhas = 1;
Pilha * pilhaParam = NULL;
noLabel * primeiraLabel = NULL;
noLabel * ultimaLabel = NULL;
escopos * primeiroEscopo = NULL;
escopos * ultimoEscopo = NULL;
int memLocG = 0; // memória local global
int teste;
int numeroDeParametros = 0;
int flagAlocGlobal = 1; // flag para saber se eu estou alocando variaveis globais ou nao
int flagAlocacaoParam = 0; // flag para saber se eu estou alocando parametros ou nao
char * ListaInstStr[50] = {"add","addi","sub","subi","mult","multi","div","divi","and","andi","or","ori",
"slt","sgt","slet","sget","set","sdt","sgti","sleti","sgeti","seti","sdti","sll","srl","slti",
"mod","jr","modi","bltz","bgtz","beqz","beq","bne","lw","sw","jump","jal","halt","nop","input","output","lui","lcd","lhd","swi","secao","jalr","mfc0","quantum"};

// 32..63 so aparecem em salvaContexto/restauraContexto: no SO, o registrador
// 32 + r e o registrador r do programa (../ProcessadorMips/CPU.v, bit 5 do banco).
char * ListaRegStr[64] = {"r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","r13","r14","r15","r16","r17","r18","r19","r20","r21","r22","r23","r24","r25","r26","r27","r28","r29","r30","r31",
"u0","u1","u2","u3","u4","u5","u6","u7","u8","u9","u10","u11","u12","u13","u14","u15","u16","u17","u18","u19","u20","u21","u22","u23","u24","u25","u26","u27","u28","u29","u30","u31"};
void insereInstJ(instrucao inst, char * label){
    if(primeiraInstrucao == NULL){
        primeiraInstrucao = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        primeiraInstrucao->inst = inst;
        primeiraInstrucao->endereco = (char *)malloc(sizeof(char)*strlen(label));
        strcpy(primeiraInstrucao->endereco, label);
        primeiraInstrucao->prox = NULL;
        primeiraInstrucao->tipo = 0;
        ultimaInstrucao = primeiraInstrucao;
    }else{
        NoInstrucao * novo = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        novo->inst = inst;
        novo->endereco = (char *)malloc(sizeof(char)*strlen(label));
        strcpy(novo->endereco, label);
        novo->prox = NULL;
        novo->tipo = 0;
        ultimaInstrucao->prox = novo;
        ultimaInstrucao = novo;
    }
    numLinhas++;
}

void insereInstR(instrucao inst,registradores reg1,registradores reg2,registradores reg3){
        NoInstrucao * novo = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        novo->inst = inst;
        novo->reg1 = reg1;
        novo->reg2 = reg2;
        novo->reg3 = reg3;
        novo->prox = NULL;
        novo->tipo = 1;
        ultimaInstrucao->prox = novo;
        ultimaInstrucao = novo;
    
    numLinhas++;
}

void insereInstI(instrucao inst,registradores reg1,registradores reg2,char* imediato){
        if(primeiraInstrucao == NULL){
        primeiraInstrucao = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        primeiraInstrucao->inst = inst;
        primeiraInstrucao->reg1 = reg1;
        primeiraInstrucao->prox = NULL;
        primeiraInstrucao->reg2 = reg2;
        primeiraInstrucao->imediato = (char *)malloc(sizeof(char)*strlen(imediato));
        strcpy(primeiraInstrucao->imediato, imediato);
        primeiraInstrucao->tipo = 2;
        ultimaInstrucao = primeiraInstrucao;
    }else{
        
        NoInstrucao * novo = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        novo->inst = inst;
        novo->reg1 = reg1;
        novo->reg2 = reg2;
        novo->imediato = (char *)malloc(sizeof(char)*strlen(imediato));
        strcpy(novo->imediato, imediato);
        novo->prox = NULL;
        novo->tipo = 2;
        ultimaInstrucao->prox = novo;
        ultimaInstrucao = novo;
    }
    numLinhas++;
}

void insereInstIO(instrucao inst,registradores reg){

    if(primeiraInstrucao == NULL){
        primeiraInstrucao =(NoInstrucao*)malloc(sizeof(NoInstrucao));
        primeiraInstrucao->inst = inst;
        primeiraInstrucao->reg1 = reg;
        primeiraInstrucao->prox = NULL;
        ultimaInstrucao = primeiraInstrucao;
        primeiraInstrucao->tipo = 3;

    }else{
        NoInstrucao * novo = (NoInstrucao*)malloc(sizeof(NoInstrucao));
        novo->inst = inst;
        novo->reg1 = reg;
        novo->prox = NULL;
        novo->tipo = 3;
        ultimaInstrucao->prox = novo;
        ultimaInstrucao = novo;
    }

    numLinhas++;
}


registradores pegaRegistrador(char * reg){
    if(strcmp(reg,"$zero") == 0){
        return $zero;
    }else if(strcmp(reg,"$t0") == 0){
        return $t0;
    }else if(strcmp(reg,"$t1") == 0){
        return $t1;
    }else if(strcmp(reg,"$t2") == 0){
        return $t2;
    }else if(strcmp(reg,"$t3") == 0){
        return $t3;
    }else if(strcmp(reg,"$t4") == 0){
        return $t4;
    }else if(strcmp(reg,"$t5") == 0){
        return $t5;
    }else if(strcmp(reg,"$t6") == 0){
        return $t6;
    }else if(strcmp(reg,"$t7") == 0){
        return $t7;
    }else if(strcmp(reg,"$t8") == 0){
        return $t8;
    }else if(strcmp(reg,"$t9") == 0){
        return $t9;
    }else if(strcmp(reg,"$t10") == 0){
        return $t10;
    }else if(strcmp(reg,"$t11") == 0){
        return $t11;
    }else if(strcmp(reg,"$t12") == 0){
        return $t12;
    }else if(strcmp(reg,"$t13") == 0){
        return $t13;
    }else if(strcmp(reg,"$t14") == 0){
        return $t14;
    }else if(strcmp(reg,"$t15") == 0){
        return $t15;
    }else if(strcmp(reg,"$t16") == 0){
        return $t16;
    }else if(strcmp(reg,"$t17") == 0){
        return $t17;
    }else if(strcmp(reg,"$t18") == 0){
        return $t18;
    }else if(strcmp(reg,"$t19") == 0){
        return $t19;
    }else if(strcmp(reg,"$t20") == 0){
        return $t20;
    }else if(strcmp(reg,"$t21") == 0){
        return $t21;
    }else if(strcmp(reg,"$t22") == 0){
        return $t22;
    }else if(strcmp(reg,"$t23") == 0){
        return $t23;
    }else if(strcmp(reg,"$t24") == 0){
        return $t24;
    }else if(strcmp(reg,"$t25") == 0){
        return $t25;
    }else if(strcmp(reg,"$t26") == 0){
        return $aux;
    }else if(strcmp(reg,"$rf") == 0){
        return $rf;
    }else if(strcmp(reg,"$t28") == 0){
        return $fp;
    }else if(strcmp(reg,"$t29") == 0){
        return $sp;
    }else if(strcmp(reg,"$t30") == 0){
        return $ra;
    }
    return 99;
} 

void criaLabel(char * label){

    noLabel* novo = (noLabel*)malloc(sizeof(noLabel));
    novo->nome = (char*)malloc(strlen(label)*sizeof(char));
    strcpy(novo->nome,label);
    novo->prox = NULL;
    novo->linha = numLinhas;

    if(primeiraLabel == NULL){
        primeiraLabel = novo;
        ultimaLabel = novo;
    }else{
        ultimaLabel->prox = novo;
        ultimaLabel = novo;
    }

}

int pegaLinhaLabel(char * label){
    noLabel* temp = primeiraLabel;
    while(temp != NULL ){
        if(strcmp(temp->nome,label) == 0){
            break;
        }
        temp = temp->prox;
    }
    if(temp != NULL){
        return temp->linha;
    }
    // Alvo numerico ("128"): endereco absoluto, usado pelo executar(). Nenhuma
    // label gerada pelo compilador e so digitos. Devolve no mesmo formato das
    // labels (linha = endereco + 1), que e o que os chamadores esperam.
    if(label[0] != '\0' && strspn(label,"0123456789") == strlen(label)){
        return atoi(label) + 1;
    }
    return -1;
}

escopos * criaEscopo(char* nome){
    escopos * novo = (escopos*)malloc(sizeof(escopos));
    novo->nome = (char*)malloc(strlen(nome)*sizeof(char));
    strcpy(novo->nome,nome);
    novo->prox = NULL;
    return novo;
}

escopos * procuraEscopo(char * nome){
    escopos * temp = primeiroEscopo;
    while(temp != NULL){
        if(strcmp(temp->nome,nome) == 0){
            return temp;
        }
        temp = temp->prox;
    }
    return NULL;
}

variavel * criaVariavel(char * nome, int posMemoria, int posMemEscopo){
    variavel * novo = (variavel*)malloc(sizeof(variavel));
    novo->nome = (char*)malloc(strlen(nome)*sizeof(char));
    strcpy(novo->nome,nome);
    novo->posMemoria = posMemoria;
    novo->posicaoMemEscopo = posMemEscopo;
    novo->prox = NULL;
    return novo;
}

void insereVar(char * nomeVar, char* nomeEscopo, int posMemoria, int memSize){
    escopos * escopo = procuraEscopo(nomeEscopo);
    if(primeiroEscopo == NULL){
        primeiroEscopo = criaEscopo(nomeEscopo);
        ultimoEscopo = primeiroEscopo;
        escopo = primeiroEscopo;
        escopo->mem = 0;
    }else{
        if(escopo == NULL){
            escopo = criaEscopo(nomeEscopo);
            ultimoEscopo->prox = escopo;
            ultimoEscopo = escopo;
            escopo->mem = 0;

        }
    }
    escopo->mem = escopo->mem + memSize;
    variavel * aux = escopo->variaveis;
    if(strcmp(nomeEscopo,"global") == 0){
        if(aux == NULL){
            escopo->variaveis = criaVariavel(nomeVar,63-memLocG,memLocG);
        }else{
            while(aux->prox != NULL && aux != NULL){
                aux = aux->prox;
            }
        aux->prox = criaVariavel(nomeVar,63-memLocG,memLocG);
        }
    memLocG = memLocG + memSize;

    }else if(strcmp(nomeEscopo,"main") == 0){
        if(aux == NULL){
            escopo->variaveis = criaVariavel(nomeVar,posMemoria,escopo->mem-1);
        }else{
            while(aux->prox != NULL && aux != NULL){
                 aux = aux->prox;
            }
        aux->prox = criaVariavel(nomeVar,posMemoria,escopo->mem-1);

        }
    }else{
        if(aux == NULL){
            // tem +1 por causa do $ra e $fp
            escopo->variaveis = criaVariavel(nomeVar,posMemoria,escopo->mem-1);
        }else{
            while(aux->prox != NULL && aux != NULL){
                 aux = aux->prox;
            }
        aux->prox = criaVariavel(nomeVar,posMemoria,escopo->mem-1);
        }
    }
}

int pegaPosMemoria(char* nomeVar,char* nomeEscopo)
{
    escopos * escopo = procuraEscopo(nomeEscopo);
    variavel * aux = escopo->variaveis;
    while(aux != NULL){
        if(strcmp(aux->nome,nomeVar) == 0){
            return aux->posicaoMemEscopo;
        }
        aux = aux->prox;
    }
    return -1;
}

registradores operandoReg(arg a){
    char valor[16];
    if(a.type == Const){
        sprintf(valor,"%d",a.conteudo.val);
        insereInstI(ADDI,$zero,$aux,valor);
        return $aux;
    }
    return pegaRegistrador(a.conteudo.nome);
}

int dobraConst(Quad* q){
    int a, b, r;
    if(q->arg1.type != Const || q->arg2.type != Const) return 0;
    a = q->arg1.conteudo.val;
    b = q->arg2.conteudo.val;
    switch(q->op){
        case slt:  r = a <  b; break;
        case sgt:  r = a >  b; break;
        case slet: r = a <= b; break;
        case sget: r = a >= b; break;
        case set:  r = a == b; break;
        case sdt:  r = a != b; break;
        default:   return 0;
    }
    insereInstI(ADDI,$zero,pegaRegistrador(q->out.conteudo.nome),r ? "1" : "0");
    return 1;
}

 NoInstrucao * geraAssembly(Quad* q){
    char temp[50];
    char temp2[50];
    insereInstI(ADDI,$sp,$sp,"0");
    insereInstI(ADDI,$fp,$fp,"0");
    while(flagAlocGlobal == 1)
    {
        if(q->op == allocaMemVar)
        {
            flagAlocGlobal = 1;
            sprintf(temp,"%d",63-memLocG);
            insereInstI(SW,$zero,$zero,temp);
            insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,63-memLocG,1);
            q = q->prox;

        }
        else if( q->op == allocaMemVet)
        {
            if(q->out.conteudo.val > 0)
                {
                    flagAlocGlobal = 1;
                    int indice;
                    for(indice = 0; indice <= q->out.conteudo.val; indice++)
                    {   
                        //63-memLocG e a pos da memoria que vai ser alocada
                        if(indice == 0)
                        {
                            sprintf(temp,"%d",63-memLocG - q->out.conteudo.val);
                            insereInstI(ADDI,$zero,$aux,temp);  //salva o endereco no 0 e os proximos 10 sao os valores note que ele aloca o numero n de espacos, a variavel com o valor do endereco fica no fim e ela aponta para o comeco da lista
                            sprintf(temp,"%d",63-memLocG);
                            insereInstI(SW,$zero,$aux,temp);
                        }else
                        {
                            sprintf(temp,"%d",63-memLocG-indice);
                            insereInstI(SW,$zero,$zero,temp); // guarda o vetor na memoria global posicao por posicao, inicializando com 0
                        }
                    }
                    insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,q->out.conteudo.val);
                }else
                {
                    flagAlocGlobal = 1;
                    sprintf(temp,"%d",63-memLocG); // pega a memoria global gasta - o topo
                    insereInstI(SW,$zero,$zero,temp); // guarda o vetor na memoria global
                    insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,1);
                }
            q = q->prox;        
        }
        else
        {
            flagAlocGlobal = 0;
            insereInstJ(JUMP,"main");
        }
        
    }
        
    
    while(q != NULL){
        //Intruções R
        if(q->op == add){
            if(q->arg1.type == String && q->arg2.type == String){
                insereInstR(ADD,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome));
            }else if(q->arg1.type == String && q->arg2.type == Const){
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(ADDI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);

            }else if(q->arg2.type ==  String && q->arg1.type == Const){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(ADDI,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                // soma de dois imediatos não foi implementada
            }
        }

        if(q->op == sub){
            
            if(q->arg1.type == String && q->arg2.type == String){
                insereInstR(SUBB,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome));

            }else if(q->arg1.type == Const && q->arg2.type == String){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(SUBI,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            
            }else if(q->arg1.type == String && q->arg2.type == Const){
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(SUBI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                // sub de dois imediatos não foi implementada
            }
    }
        
        if(q->op == divi){

            if(q->arg1.type == String && q->arg2.type == String){
                insereInstR(DIVV,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome));
        
            }else if(q->arg1.type == Const && q->arg2.type == String){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(DIVI,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else if(q->arg1.type == String && q->arg2.type == Const){
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(DIVI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                // div de dois imediatos não foi implementada
            }
        }
        
        if(q->op == mul){

            if(q->arg1.type == String && q->arg2.type == String){
                insereInstR(MULT,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome));
            }else if(q->arg1.type == Const && q->arg2.type == String){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(MULTI,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);

            }else if(q->arg1.type == String && q->arg2.type == Const){
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(MULTI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                // mul de dois imediatos não foi implementada
            } 
        }
        
        if(q->op == iff){       
            // iff -> se falso entra, não da branch
            insereInstI(BEQ,pegaRegistrador(q->arg1.conteudo.nome),$zero,q->arg2.conteudo.nome);
        }
        
        
        if(q->op == call){
            int numParam = q->arg2.conteudo.val;
            char * paramList[numParam];
            int tiposParam[numParam];
            int i = 0;
            int refParam = 0;
            if(!strcmp(q->arg1.conteudo.nome,"input")){
                insereInstIO(INPUT,$rf);                
                insereInstIO(OUTPUT,$rf); // imprime o valor lido
            }else if(!strcmp(q->arg1.conteudo.nome,"output")){
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));
                    insereInstIO(OUTPUT,$aux);
                }else if(pilhaParam->topo->tipo == 1){
                    // desempilha o registrador e joga no output -- tipo = 1 => output é um registrador
                    insereInstIO(OUTPUT,pegaRegistrador(desempilhar(pilhaParam)));
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"lerHD")){
                // lerHD(endereco): $rf <- hd[endereco]. LHD rt, imm(rs), como o LW.
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(LHD,$zero,$rf,desempilhar(pilhaParam));   // endereco constante
                }else{
                    insereInstI(LHD,pegaRegistrador(desempilhar(pilhaParam)),$rf,"0");
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"escreveInstr")){
                // escreveInstr(endereco, valor): iram[endereco] <- valor. SWI rt, imm(rs),
                // como o SW. Os parametros saem da pilha ao contrario: valor primeiro.
                registradores valor;
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));  // valor constante vai para $aux
                    valor = $aux;
                }else{
                    valor = pegaRegistrador(desempilhar(pilhaParam));
                }
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(SWI,$zero,valor,desempilhar(pilhaParam)); // endereco constante
                }else{
                    insereInstI(SWI,pegaRegistrador(desempilhar(pilhaParam)),valor,"0");
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"executar")){
                // executar(endereco): salta para o programa carregado e grava o $ra do
                // SO (o JAL/JALR ainda e instrucao do SO: modo preso a instrucao,
                // PLANO-SO.md item 4b). O HALT ou o timer voltam para depois desta
                // chamada. Constante vira JAL; registrador (o EPC do Marco 3) vira JALR.
                if(pilhaParam->topo->tipo == 0){
                    insereInstJ(JAL,desempilhar(pilhaParam));
                }else{
                    insereInstR(JALR,pegaRegistrador(desempilhar(pilhaParam)),$zero,$zero);
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"lerEPC")
                  || !strcmp(q->arg1.conteudo.nome,"lerCausa")){
                // lerEPC() / lerCausa(): $rf <- EPC (onde o programa parou) ou CAUSA
                // (1 = HALT, 2 = timer). MFC0 rt, imm: o imediato so escolhe qual dos
                // dois; o valor vem do ProgramCounter por fio (entrada H do MUX8).
                insereInstI(MFC0,$zero,$rf,strcmp(q->arg1.conteudo.nome,"lerEPC") ? "1" : "0");
            }else if(!strcmp(q->arg1.conteudo.nome,"definirQuantum")){
                // definirQuantum(q): o programa roda q instrucoes e volta ao SO; 0 desliga
                // a preempcao. QUANTUM rs (so tem efeito no SO); constante passa por $aux.
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));
                    insereInstIO(QUANTUM,$aux);
                }else{
                    insereInstIO(QUANTUM,pegaRegistrador(desempilhar(pilhaParam)));
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"definirSecao")){
                // definirSecao(s): o programa passa a usar a secao s da RAM. SECAO rs
                // (so tem efeito no SO); constante passa por $aux.
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));
                    insereInstIO(SECAO,$aux);
                }else{
                    insereInstIO(SECAO,pegaRegistrador(desempilhar(pilhaParam)));
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"salvaContexto")
                  || !strcmp(q->arg1.conteudo.nome,"restauraContexto")){
                // salvaContexto(e) / restauraContexto(e): RAM[e + r] <-> registrador r do
                // programa, r = 1..31 ($zero nao precisa). No SO, o registrador 32 + r e o
                // r do programa (bit 5 do banco), entao sao SW/LW comuns. O numero do
                // registrador vai na instrucao: 31 instrucoes, nao da para fazer laco.
                instrucao inst = strcmp(q->arg1.conteudo.nome,"salvaContexto") ? LW : SW;
                registradores base;
                int r;
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));   // endereco constante
                    base = $aux;
                }else{
                    base = pegaRegistrador(desempilhar(pilhaParam));
                }
                for(r = 1; r < 32; r++){
                    sprintf(temp,"%d",r);
                    insereInstI(inst,base,(registradores)(32 + r),temp);
                }
            }else if(!strcmp(q->arg1.conteudo.nome,"mostrarLcd")){
                // mostrarLcd(frase, numero): o LCD mostra a frase (constante: vai no
                // imediato) com o numero (rs; constante passa por $aux). LCD rs, imm,
                // so no SO. As frases estao no ../ProcessadorMips/LCD.v. Os parametros
                // saem da pilha ao contrario: numero primeiro.
                registradores numero;
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(ADDI,$zero,$aux,desempilhar(pilhaParam));
                    numero = $aux;
                }else{
                    numero = pegaRegistrador(desempilhar(pilhaParam));
                }
                if(pilhaParam->topo->tipo == 0){
                    insereInstI(LCD,numero,$zero,desempilhar(pilhaParam));
                }else{
                    printf("ERRO: mostrarLcd precisa de uma frase constante (o numero dela vai na instrucao)\n");
                    desempilhar(pilhaParam);
                }
            }else{
                //chamada de função => salva o numero de parametros para desempilhar ao allocar os parametros na funcao
                
                 for(i = 0; i < numParam; i++){
                     tiposParam[i] = pilhaParam->topo->tipo;
                     paramList[i] = (char*)malloc(strlen(pilhaParam->topo->parametro)*sizeof(char));
                     strcpy(paramList[i],desempilhar(pilhaParam));
                 }
                 int contAux = 0;
                 for(i = numParam; i > 0; i--)
                 {
                    
                    /*
                        sw sempre com 2 a mais dando espaco para o ra e o fp que sao obrigatorios, e depois nos allocaMem o $sp sera atualizado de verdade
                    */
                    sprintf(temp,"%d",2+contAux);
                     if(tiposParam[i-1] == 0)
                     {
                        
                         insereInstI(ADDI,$zero,$aux,paramList[i-1]);
                         insereInstI(SW,$sp,$aux,temp);
                     }else
                     {
                         // tipo 1 => registrador
                         insereInstI(SW,$sp,pegaRegistrador(paramList[i-1]),temp);
                     }
                     contAux++;
                 }
                
                insereInstJ(JAL,q->arg1.conteudo.nome);
            }

        }
    
        if(q->op == param){
            
            if(pilhaParam == NULL){
                pilhaParam =(Pilha*)malloc(sizeof(Pilha));
                inicializarPilha(pilhaParam);
            }
            
            if(q->arg1.type == Const){
                // transforma o valor inteiro em string e empilha tipo 0
                sprintf(temp,"%d",q->arg1.conteudo.val);
                empilhar(pilhaParam,temp,0);
            }else{
                // empilha o nome do registrador tipo 1
                empilhar(pilhaParam,q->arg1.conteudo.nome,1);
            }
        }

        if(q->op == move){
            if(q->arg1.type == Const){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(ADDI,$zero,pegaRegistrador(q->arg2.conteudo.nome),temp);
            }else{
                // move -> copia o valor de um registrador para outro
                insereInstI(ADDI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),"0");
            }
        }
    
        if(q->op == jump){
            insereInstJ(JUMP,q->arg1.conteudo.nome);
        }

        if(q->op == label){
            criaLabel(q->arg1.conteudo.nome);
        }

        // Comparacoes: o hardware so tem "<" (SLT), "<=" (SLET/SLETI) e "==" (SET)
        // que devolvem o resultado em registrador. ">" e ">=" saem trocando os
        // operandos; "!=" sai como 1 - (a == b). Nada aqui usa as operacoes
        // >, >= e != da ULA, que forcam o resultado em 0.
        // A constante, se houver, vai para $aux pela posicao em que aparece --
        // nunca trocando de lado com o registrador, o que inverteria a comparacao.
        if(q->op == slt && !dobraConst(q)){ // a < b
            insereInstR(SLT,operandoReg(q->arg1),operandoReg(q->arg2),pegaRegistrador(q->out.conteudo.nome));
        }

        if(q->op == sgt && !dobraConst(q)){ // a > b  ->  b < a
            insereInstR(SLT,operandoReg(q->arg2),operandoReg(q->arg1),pegaRegistrador(q->out.conteudo.nome));
        }

        if(q->op == slet && !dobraConst(q)){ // a <= b
            if(q->arg1.type == String && q->arg2.type == Const){
                // forma de uma instrucao so, que os binarios de referencia ja usam
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(SLETI,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                insereInstR(SLET,operandoReg(q->arg1),operandoReg(q->arg2),pegaRegistrador(q->out.conteudo.nome));
            }
        }

        if(q->op == sget && !dobraConst(q)){ // a >= b  ->  b <= a
            if(q->arg1.type == Const && q->arg2.type == String){
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(SLETI,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome),temp);
            }else{
                insereInstR(SLET,operandoReg(q->arg2),operandoReg(q->arg1),pegaRegistrador(q->out.conteudo.nome));
            }
        }

        if(q->op == sdt && !dobraConst(q)){ // a != b  ->  1 - (a == b)
            registradores destino = pegaRegistrador(q->out.conteudo.nome);
            insereInstR(SET,operandoReg(q->arg1),operandoReg(q->arg2),destino);
            insereInstI(ADDI,$zero,$aux,"1");
            insereInstR(SUBB,$aux,destino,destino);
        }
        if(q->op == set && !dobraConst(q))
        {
            if(q->arg1.type == String && q->arg2.type == String)
            {
                insereInstR(SET,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->out.conteudo.nome));
            }
            else if(q->arg1.type == Const && q->arg2.type == String)
            {
                sprintf(temp,"%d",q->arg1.conteudo.val);
                insereInstI(ADDI,$zero,$aux,temp);
                insereInstR(SET,pegaRegistrador(q->arg2.conteudo.nome),$aux,pegaRegistrador(q->out.conteudo.nome));
            }else if(q->arg1.type == String && q->arg2.type == Const)
            {
                sprintf(temp,"%d",q->arg2.conteudo.val);
                insereInstI(ADDI,$zero,$aux,temp);
                insereInstR(SET,pegaRegistrador(q->arg1.conteudo.nome),$aux,pegaRegistrador(q->out.conteudo.nome));
            }
        }

        if(q->op ==  fun){
            criaLabel(q->arg1.conteudo.nome);
            if(strcmp("main",q->arg1.conteudo.nome) != 0){ 
                insereInstI(SW,$sp,$ra,"0"); 
                insereInstI(ADDI,$sp,$sp,"1");
                insereVar("$ra",q->arg1.conteudo.nome,0,1);

                insereInstI(SW,$sp,$fp,"0");
                insereInstI(ADDI,$sp,$sp,"1");
                insereVar("$fp",q->arg1.conteudo.nome,0,1);
                insereInstI(SUBI,$sp,$fp,"2"); //calculo do novo $fp, guardando o antigo $fp
                if(q->prox->op == allocaMemVar || q->prox->op == allocaMemVet)
                {
                    //alocacao de parametros sempre ocorre apos o fun
                    flagAlocacaoParam = 1;
                }
            }
        }

        if(q->op == endF){
            
            if(strcmp("main",q->arg1.conteudo.nome)){
                escopos * guardaNo = procuraEscopo(q->arg1.conteudo.nome); 
                sprintf(temp,"%d",guardaNo->mem);
                insereInstI(SUBI,$sp,$sp,temp);
                insereInstI(LW,$fp,$ra,"0");
                insereInstI(LW,$fp,$fp,"1");    // apos a execução da função o $fp volta para a sua origem 
                insereInstR(JR,$ra,$zero,$zero);
            }else{
                insereInstR(HALT,$zero,$zero,$zero);
            }

        }

        /*
        lembrar que arg1 = rs, arg2 = rt, out = rd, manter sempre a ordem lembrando da arquitetura do processador
        $sp so aloca para variaveis locais
        */

        if(q->op == allocaMemVar){
            /*
                falta a inserção das variaveis em lista com a posição da memoria em que elas estão
            */
            // se for global -> começa em baixo, se for local começa no topo
            if(!strcmp(q->arg1.conteudo.nome,"global")){
                sprintf(temp,"%d",63-memLocG);
                insereInstI(SW,$zero,$zero,temp);
                insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,63-memLocG,1);
            }else{
                if(flagAlocacaoParam == 1)
                {
                    insereInstI(ADDI,$sp,$sp,"1");
                    insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,1);
                    if(q->prox->op == allocaMemVet || q->prox->op == allocaMemVar)
                    {
                        // se for alocação de variaveis, incrementa o sp => unico problema é caso tenha alocacao de memoria logo apos a alocacao dos param -> mas como é mais para inicializar não há problema
                        flagAlocacaoParam = 1;
                    }else{
                        flagAlocacaoParam = 0;
                    }
                }else{                
                insereInstI(SW,$sp,$zero,"0"); // deixa a posição de memoria guardada e atribui o valor 0 para elas
                insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,1);
                insereInstI(ADDI,$sp,$sp,"1");
                }
            }
            
        }

        if(q->op == allocaMemVet){
            if(strcmp(q->arg1.conteudo.nome,"global")==0){
                if(q->out.conteudo.val > 0)
                {
                    insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,q->out.conteudo.val);
                    sprintf(temp,"%d",63-memLocG); // pega a memoria global gasta - o topo
                    insereInstI(SW,$zero,$zero,temp); // guarda o vetor na memoria global
                }else
                {
                    insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,1);
                    sprintf(temp,"%d",63-memLocG); // pega a memoria global gasta - o topo
                    insereInstI(SW,$zero,$zero,temp); // guarda o vetor na memoria global
                }
                
            }else{
                    if(q->out.conteudo.val > 0){
                    
                        sprintf(temp,"%d",q->out.conteudo.val);
                        insereInstI(SW,$sp,$zero,0);
                        insereInstI(ADDI,$sp,$sp,temp);
                        insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,q->out.conteudo.val);

                    }else if(q->out.conteudo.val == 0){
                        //allocacao de vetor como parametro
                        insereVar(q->arg2.conteudo.nome,q->arg1.conteudo.nome,0,1);
                        insereInstI(ADDI,$sp,$sp,"1");
                    }
            }
            
        }
        /*
            No exemplo ele quando ele declara as var ele deixa $fp de ref para a var e $zero para as memoria globais
        */
        if(q->op == storeVar){
            
            if(q->arg1.type == String){
                if(strcmp(q->out.conteudo.nome,"global")){
                    // store local
                    sprintf(temp,"%d",pegaPosMemoria(q->arg2.conteudo.nome,q->out.conteudo.nome));
                    insereInstI(SW,$fp,pegaRegistrador(q->arg1.conteudo.nome),temp);
                }else{
                    // store global
                    sprintf(temp,"%d",63-pegaPosMemoria(q->arg2.conteudo.nome,q->out.conteudo.nome));
                    insereInstI(SW,$zero,pegaRegistrador(q->arg1.conteudo.nome),temp);

                }
                
            }else if(q->arg1.type == Const){
                sprintf(temp2,"%d",q->arg1.conteudo.val);
                insereInstI(ADDI,$zero,$aux,temp2);
                if(strcmp(q->out.conteudo.nome,"global")){
                    // store local
                    sprintf(temp,"%d",pegaPosMemoria(q->arg2.conteudo.nome,q->out.conteudo.nome));
                    sprintf(temp2,"%d",q->arg1.conteudo.val);
                    insereInstI(SW,$fp,$aux,temp);
                }else{
                    sprintf(temp,"%d",63-pegaPosMemoria(q->arg2.conteudo.nome,q->out.conteudo.nome));
                    sprintf(temp2,"%d",q->arg1.conteudo.val);
                    insereInstI(SW,$zero,$aux,temp);
                }     
            }
        }

        if(q->op == storeVet){

            if(q->arg1.type == String){
                insereInstI(SW,pegaRegistrador(q->arg2.conteudo.nome),pegaRegistrador(q->arg1.conteudo.nome),"0");
            }else{
                sprintf(temp2,"%d",q->arg1.conteudo.val);
                insereInstI(ADDI,$zero,$aux,temp2);
                insereInstI(SW,pegaRegistrador(q->arg2.conteudo.nome),$aux,"0");
            }
        }
        /*
            guarda valores nos indices dos vetores -> calcula o endereço e fazer o store usando valores dos registradores
        */
       if(q->op == loadVar){
                        
                if(strcmp(q->arg1.conteudo.nome,"global")){
                    //load local
                    //pega a posicao em relacao ao fp
                    sprintf(temp,"%d",pegaPosMemoria(q->arg2.conteudo.nome,q->arg1.conteudo.nome));
                    insereInstI(LW,$fp,pegaRegistrador(q->out.conteudo.nome),temp);
                }else{
                    //load global => como comeca no topo, entao temos 63(topo) - a pos em relacao ao topo
                    sprintf(temp,"%d",63-pegaPosMemoria(q->arg2.conteudo.nome,q->arg1.conteudo.nome));
                    insereInstI(LW,$zero,pegaRegistrador(q->out.conteudo.nome),temp);
                }

       }

       if(q->op == loadVet){

            insereInstI(LW,pegaRegistrador(q->arg1.conteudo.nome),pegaRegistrador(q->arg2.conteudo.nome),"0");

       }

       if(q->op == empilha){
            //alteracoes => a funcao do empilha vai ser embutida no call
        }
    
       if(q->op == desempilha){
       }
       
        /*
            A ideia vai ser salvar var globais no começo, de forma que elas sempre vão ter que ser declaradas no começo do código,
            deixar um indicador avisando até que parte vão ter var globais
        */

        




 
        q = q->prox;

    }
    
    imprimeInstrucoes();
    return primeiraInstrucao;
    
}

void imprimeLabel(){
    noLabel * temp = primeiraLabel;
    while(temp != NULL){
        temp = temp->prox;
    }
}

void imprimeInstrucoes(){

    FILE * f = fopen("saidas/assembly.txt","w"); 
    NoInstrucao * p = primeiraInstrucao;
    NoInstrucao * aux;
    noLabel * temp = primeiraLabel;
    int count = 1;
    int atraso = 0;
    while(p != NULL){

        if(p->tipo == 0){
           
            fprintf(f,"%s , %i \n",ListaInstStr[p->inst],pegaLinhaLabel(p->endereco));
            
            

        }else if(p->tipo == 1){
            fprintf(f,"%s , %s , %s , %s \n",ListaInstStr[p->inst],ListaRegStr[p->reg1],ListaRegStr[p->reg2],ListaRegStr[p->reg3]);
        }else if(p->tipo == 2){
            fprintf(f,"%s , %s , %s , %s \n",ListaInstStr[p->inst],ListaRegStr[p->reg1],ListaRegStr[p->reg2],p->imediato);
        }else if(p->tipo == 3){
            fprintf(f,"%s , %s \n",ListaInstStr[p->inst],ListaRegStr[p->reg1]);
        }
        p = p->prox;
        count++;
    }
    printf("Assembly gerado com sucesso!\n");

}
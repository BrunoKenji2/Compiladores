int pcs[10];

/* copia o slot k do HD para a IRAM [896..], relocando J/JAL/BEQ */
void carrega(int k)
{
    int s;
    int base;
    int tam;
    int i;
    int w;
    int op;

    s = 128;
    base = k * s;
    tam = lerHD(base);
    i = 0;
    while (i < tam) {
        w = lerHD(base + 1 + i);
        op = w / 4096 / 4096 / 4;
        /* deslocamento para pegar o opcode limitado em razao do tamanho do imm da divisao */
        if (op == 28) w = w + 896;
        if (op == 29) w = w + 896;
        if (op == 19) w = w + 896;
        escreveInstr(896 + i, w);
        i = i + 1;
    }
}

void main(void)
{
    int s;
    int modo;
    int n;
    int j;
    int k;
    int vivos;
    int atual;
    int base;
    int causa;
    int q;

    s = 128;
    k = 0;

    /* reseta programas escolhidos */
    while (k < 10) {
        pcs[k] = 0;
        k = k + 1;
    }

    /* menu */
    mostrarLcd(0, 0);              /* Modo? 0=seq 1=preempc */
    modo = input();
    mostrarLcd(1, 0);              /* Quantos progs? */
    n = input();
    vivos = 0;
    j = 0;
    while (j < n) {
        mostrarLcd(2, j + 1);      /* Qual programa? escolha n. j+1 */
        k = input();
        if (k < 10) {
            if (lerHD(k * s) != 0) {
                if (pcs[k] == 0) {
                    pcs[k] = 896;
                    vivos = vivos + 1;
                    j = j + 1;
                }
            }
        }
    }
    q = 0;
    if (modo == 1) q = 32;
    definirQuantum(q);             /* 0 = sem preempcao */

    /* round-robin: cada volta passa pelos slots 0..9 */
    atual = 10;                    /* nenhum programa na IRAM */
    k = 0;
    while (vivos > 0) {
        if (pcs[k] != 0) {
            if (k != atual) {
                mostrarLcd(3, k);  /* Carregando do HD, programa k */
                carrega(k);
                atual = k;
            }
            base = k * s;
            definirSecao(k + 1);
            if (pcs[k] == 896) restauraContexto(1984);    /* comeca: registradores zerados */
            else restauraContexto(base + 192);            /* continua: os registradores dele */
            mostrarLcd(4, k);      /* Rodando, programa k */
            executar(pcs[k]);      /* JALR: volta aqui no HALT ou no timer */
            causa = lerCausa();
            if (causa == 1) {
                mostrarLcd(6, k);  /* Terminou, programa k */
                pcs[k] = 0;
                vivos = vivos - 1;
            } else {
                mostrarLcd(5, k);  /* Timer: troca, tirou o programa k */
                salvaContexto(base + 192);
                pcs[k] = lerEPC();
            }
        }
        k = k + 1;
        if (k == 10) k = 0;
    }
    mostrarLcd(7, 0);              /* Fim da rodada */
}

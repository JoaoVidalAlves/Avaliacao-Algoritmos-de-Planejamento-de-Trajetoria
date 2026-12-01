/*
 * A* (A-Star) em C
 * Planejamento de trajetoria em grade (Robotics Grid Studio)
 *
 * Compilar:  gcc astar.c -o astar
 * Rodar:     ./astar
 *
 * Premissas do trabalho (Avaliacao 02 - AEDS):
 *   - o robo anda so em 4 direcoes (cima, baixo, esquerda, direita)
 *   - nao atravessa obstaculos e nao sai da matriz
 *   - cada movimento entre celulas vizinhas custa 1
 *
 * Legenda da matriz: 0 = livre | 1 = obstaculo | 2 = inicio (S) | 3 = alvo (G)
 *
 * Os tres numeros do A*:
 *   g = passos ja dados desde o inicio ate uma celula
 *   h = estimativa de passos que faltam dela ate o alvo
 *   f = g + h  (a "nota" da celula: quanto menor, mais promissora)
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

/* ================================================================== */
/*  1) MAPA: COLE AQUI A MATRIZ EXPORTADA PELO GERADOR (aba C/C++)     */
/*     Troque tudo entre as linhas "INICIO" e "FIM" pela sua matriz.   */
/*     Nenhuma outra parte do codigo precisa ser alterada.             */
/* ================================================================== */
/* ----- INICIO DA MATRIZ ----- */
#define ROWS 20
#define COLS 20
const int grid[ROWS][COLS] = {
  { 2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
  { 0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0 },
  { 0,1,1,1,1,1,0,0,1,0,0,1,1,1,1,1,1,1,0,0 },
  { 0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,1,0,0 },
  { 0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,1,0,0 },
  { 0,1,1,1,0,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0 },
  { 0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0 },
  { 0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,1 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0 },
  { 1,1,1,1,1,1,1,1,1,1,1,0,0,1,0,1,1,1,1,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0 },
  { 0,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
  { 0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0 },
  { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,0,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0 },
  { 0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
  { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3 }
};
/* ----- FIM DA MATRIZ ----- */

/* Nomes em portugues para o resto do codigo (o gerador usa ROWS/COLS) */
#define LINHAS   ROWS
#define COLUNAS  COLS

/* O que cada numero da matriz significa (altere se mudar no gerador) */
#define VALOR_LIVRE      0
#define VALOR_OBSTACULO  1
#define VALOR_INICIO     2
#define VALOR_ALVO       3

#define TOTAL_CELULAS  (LINHAS * COLUNAS)
#define INFINITO       1000000000

/* Uma posicao na matriz */
typedef struct {
    int linha;
    int coluna;
} Posicao;

/*
 * NUMERO DA CELULA: para guardar uma celula num unico int, damos um numero
 * para cada uma, como numerar as poltronas de um cinema fileira por fileira:
 *     numero = linha * COLUNAS + coluna
 * Para voltar:  linha = numero / COLUNAS   e   coluna = numero % COLUNAS
 */

/* ================================================================== */
/*  2) FUNCOES AUXILIARES                                              */
/* ================================================================== */

/* Procura na matriz a celula com o valor dado (ex.: 2 = inicio). */
bool achar_posicao(int valor, Posicao *posicao) {
    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++)
            if (grid[linha][coluna] == valor) {
                posicao->linha = linha;
                posicao->coluna = coluna;
                return true;
            }
    return false;
}

/* A celula existe (esta dentro da matriz) e nao e parede? */
bool celula_livre(int linha, int coluna) {
    return linha >= 0 && linha < LINHAS &&
           coluna >= 0 && coluna < COLUNAS &&
           grid[linha][coluna] != VALOR_OBSTACULO;
}

/* ================================================================== */
/*  APRESENTACAO DO RESULTADO                                          */
/* ================================================================== */

/* Desenha o mapa: # parede, . livre, S inicio, G alvo, * percurso.
 * Cada celula usa 2 caracteres para o desenho ficar mais quadrado no terminal. */
static void imprimir_mapa(char mapa[LINHAS][COLUNAS]) {
    for (int linha = 0; linha < LINHAS; linha++) {
        for (int coluna = 0; coluna < COLUNAS; coluna++) {
            putchar(mapa[linha][coluna]);
            putchar(mapa[linha][coluna]);
        }
        putchar('\n');
    }
}

/*
 * Apresenta o percurso encontrado: desenha o mapa com o caminho e mostra a
 * sequencia de posicoes (linha,coluna) percorridas pelo robo.
 * Se nao existir trajetoria valida, informa isso.
 */
void imprimir_percurso(bool achou, const int *caminho, int qtd_caminho) {
    /* Monta o desenho: numeros da matriz viram letras */
    char mapa[LINHAS][COLUNAS];
    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++)
            mapa[linha][coluna] = grid[linha][coluna] == VALOR_OBSTACULO ? '#' :
                                  grid[linha][coluna] == VALOR_INICIO    ? 'S' :
                                  grid[linha][coluna] == VALOR_ALVO      ? 'G' : '.';

    if (achou)
        for (int i = 1; i < qtd_caminho - 1; i++)   /* sem sobrescrever S e G */
            mapa[caminho[i] / COLUNAS][caminho[i] % COLUNAS] = '*';

    imprimir_mapa(mapa);
    printf("\n");

    if (!achou) {
        printf("Percurso: nenhuma trajetoria valida entre o inicio e o alvo.\n");
        return;
    }

    printf("Percurso (%d posicoes, %d movimentos):\n", qtd_caminho, qtd_caminho - 1);
    for (int i = 0; i < qtd_caminho; i++) {
        printf("(%d,%d)", caminho[i] / COLUNAS, caminho[i] % COLUNAS);
        if (i < qtd_caminho - 1) {
            printf(" -> ");
            if ((i + 1) % 8 == 0) printf("\n");   /* quebra a linha a cada 8 posicoes */
        }
    }
    printf("\n");
}

/* ================================================================== */
/*  3) FILA DE CANDIDATAS (a "lista aberta", feita com um heap)        */
/*                                                                     */
/*  Funciona como a fila de um pronto-socorro: sempre atende primeiro  */
/*  o caso mais urgente, aqui a celula com MENOR f = g + h.            */
/* ================================================================== */
typedef struct {
    int numero_celula;   /* linha * COLUNAS + coluna */
    int f;               /* g + h */
} Candidata;

/* Uma celula pode entrar mais de uma vez (quando achamos um caminho
 * melhor ate ela), e cada celula e inserida no maximo por 4 vizinhos:
 * 4 * TOTAL_CELULAS e suficiente. */
static Candidata fila[4 * TOTAL_CELULAS + 1];
static int fila_tamanho;

/* Coloca no fim e "sobe" enquanto o f for menor que o do pai. */
static void fila_inserir(int numero_celula, int f) {
    int posicao = fila_tamanho++;
    fila[posicao].numero_celula = numero_celula;
    fila[posicao].f = f;

    while (posicao > 0) {
        int posicao_pai = (posicao - 1) / 2;
        if (fila[posicao_pai].f <= fila[posicao].f) break;

        Candidata troca = fila[posicao_pai];
        fila[posicao_pai] = fila[posicao];
        fila[posicao] = troca;
        posicao = posicao_pai;
    }
}

/* Tira e devolve a candidata de menor f (sempre na posicao 0). */
static Candidata fila_remover_menor(void) {
    Candidata menor_f = fila[0];
    fila[0] = fila[--fila_tamanho];   /* a ultima vai para o topo e "desce" */

    int posicao = 0;
    while (1) {
        int filho_esq = 2 * posicao + 1;
        int filho_dir = 2 * posicao + 2;
        int menor = posicao;

        if (filho_esq < fila_tamanho && fila[filho_esq].f < fila[menor].f) menor = filho_esq;
        if (filho_dir < fila_tamanho && fila[filho_dir].f < fila[menor].f) menor = filho_dir;
        if (menor == posicao) break;

        Candidata troca = fila[menor];
        fila[menor] = fila[posicao];
        fila[posicao] = troca;
        posicao = menor;
    }
    return menor_f;
}

/* h: estimativa de passos ate o alvo = distancia de Manhattan
 * (quantos quarteiroes faltam em linha reta, ignorando as paredes).
 * Em grade com 4 direcoes ela nunca exagera, entao o A* acha o
 * caminho MAIS CURTO. */
static int estimativa_ate_alvo(int linha, int coluna, Posicao alvo) {
    return abs(linha - alvo.linha) + abs(coluna - alvo.coluna);
}

/* ================================================================== */
/*  4) O ALGORITMO A*                                                  */
/*                                                                     */
/*  Entrada : inicio, alvo, e um vetor "caminho" com espaco para        */
/*            TOTAL_CELULAS posicoes                                   */
/*  Saida   : true se achou. Em "caminho" ficam os numeros das celulas */
/*            do inicio ao alvo; "qtd_caminho" = quantas celulas;      */
/*            "celulas_visitadas" = quantas celulas foram expandidas.  */
/* ================================================================== */
bool astar(Posicao inicio, Posicao alvo, int *caminho, int *qtd_caminho, int *celulas_visitadas) {
    /* A "ficha" de cada celula, nas mesmas posicoes [linha][coluna] do mapa.
     * Sao static para nao estourar a pilha em mapas grandes. */
    static int  passos[LINHAS][COLUNAS];     /* g: passos dados desde o inicio           */
    static int  veio_de[LINHAS][COLUNAS];    /* numero da celula anterior (-1 = nenhuma) */
    static bool visitada[LINHAS][COLUNAS];   /* ja foi explorada?                        */

    /* 4 direcoes: cima, baixo, esquerda, direita */
    const int delta_linha[4]  = { -1, 1, 0, 0 };
    const int delta_coluna[4] = { 0, 0, -1, 1 };

    /* Prepara as fichas */
    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++) {
            passos[linha][coluna] = INFINITO;
            veio_de[linha][coluna] = -1;
            visitada[linha][coluna] = false;
        }

    fila_tamanho = 0;
    *celulas_visitadas = 0;
    *qtd_caminho = 0;

    /* O inicio custa 0 passos e e a primeira candidata */
    passos[inicio.linha][inicio.coluna] = 0;
    fila_inserir(inicio.linha * COLUNAS + inicio.coluna,
                 estimativa_ate_alvo(inicio.linha, inicio.coluna, alvo));

    while (fila_tamanho > 0) {
        /* a) pega a candidata mais promissora (menor f) */
        Candidata atual = fila_remover_menor();
        int linha  = atual.numero_celula / COLUNAS;
        int coluna = atual.numero_celula % COLUNAS;

        /* b) se ja foi explorada (entrada repetida e antiga), ignora */
        if (visitada[linha][coluna]) continue;
        visitada[linha][coluna] = true;
        (*celulas_visitadas)++;

        /* c) chegou no alvo? Refaz o caminho seguindo "veio_de" de tras p/ frente */
        if (linha == alvo.linha && coluna == alvo.coluna) {
            int quantidade = 0;
            for (int celula = atual.numero_celula; celula != -1;
                 celula = veio_de[celula / COLUNAS][celula % COLUNAS])
                quantidade++;                              /* conta as celulas */
            *qtd_caminho = quantidade;

            int celula = atual.numero_celula;
            for (int i = quantidade - 1; i >= 0; i--) {    /* preenche do fim p/ o comeco */
                caminho[i] = celula;
                celula = veio_de[celula / COLUNAS][celula % COLUNAS];
            }
            return true;
        }

        /* d) olha os 4 vizinhos */
        for (int direcao = 0; direcao < 4; direcao++) {
            int viz_linha  = linha  + delta_linha[direcao];
            int viz_coluna = coluna + delta_coluna[direcao];

            if (!celula_livre(viz_linha, viz_coluna)) continue;   /* fora do mapa ou parede */
            if (visitada[viz_linha][viz_coluna])      continue;   /* ja explorado */

            int novo_g = passos[linha][coluna] + 1;               /* cada passo custa 1 */
            if (novo_g < passos[viz_linha][viz_coluna]) {         /* achamos um jeito melhor */
                passos[viz_linha][viz_coluna]  = novo_g;
                veio_de[viz_linha][viz_coluna] = linha * COLUNAS + coluna;

                int novo_f = novo_g + estimativa_ate_alvo(viz_linha, viz_coluna, alvo);
                fila_inserir(viz_linha * COLUNAS + viz_coluna, novo_f);
            }
        }
    }

    return false;   /* a fila acabou: nao existe caminho */
}

/* ================================================================== */
/*  5) MAIN                                                            */
/* ================================================================== */
#define REPETICOES 1000   /* o tempo e a MEDIA de varias execucoes (o relogio e pouco preciso) */

int main(void) {
    Posicao inicio, alvo;

    if (!achar_posicao(VALOR_INICIO, &inicio) || !achar_posicao(VALOR_ALVO, &alvo)) {
        printf("Erro: a matriz precisa ter um inicio (%d) e um alvo (%d).\n",
               VALOR_INICIO, VALOR_ALVO);
        return 1;
    }
    printf("Algoritmo: A* | Mapa %dx%d\n", LINHAS, COLUNAS);
    printf("Inicio: (linha %d, coluna %d)  |  Alvo: (linha %d, coluna %d)\n\n",
           inicio.linha, inicio.coluna, alvo.linha, alvo.coluna);

    int caminho[TOTAL_CELULAS];
    int qtd_caminho = 0, celulas_visitadas = 0;
    bool achou = false;
    int execucoes = 0;

    /* Mede o tempo do planejamento: repete e tira a media */
    clock_t tempo_inicial = clock();
    while (execucoes < REPETICOES) {
        achou = astar(inicio, alvo, caminho, &qtd_caminho, &celulas_visitadas);
        execucoes++;
        if (!achou) break;   /* sem caminho: nao precisa repetir */
    }
    double tempo_ms = 1000.0 * (clock() - tempo_inicial) / CLOCKS_PER_SEC / execucoes;

    imprimir_percurso(achou, caminho, qtd_caminho);

    printf("\nPosicoes visitadas (expandidas): %d de %d\n", celulas_visitadas, TOTAL_CELULAS);
    printf("Tempo de execucao: %.4f ms (media de %d execucoes)\n", tempo_ms, execucoes);
    return 0;
}

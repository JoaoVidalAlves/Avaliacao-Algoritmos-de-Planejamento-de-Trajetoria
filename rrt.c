/*
 * RRT (Rapidly-exploring Random Tree) em C - versao em grade
 * Planejamento de trajetoria em grade (Robotics Grid Studio)
 *
 * Compilar:  gcc rrt.c -o rrt
 * Rodar:     ./rrt
 *
 * Premissas do trabalho (Avaliacao 02 - AEDS):
 *   - o robo anda so em 4 direcoes (cima, baixo, esquerda, direita)
 *   - nao atravessa obstaculos e nao sai da matriz
 *   - cada movimento entre celulas vizinhas custa 1
 *
 * Legenda da matriz: 0 = livre | 1 = obstaculo | 2 = inicio (S) | 3 = alvo (G)
 *
 * Ideia: uma arvore cresce a partir do inicio. A cada rodada sorteia-se um
 * ponto do mapa, acha-se o no da arvore mais perto dele e da-se UM passo
 * (uma celula, em 4 direcoes) rumo ao ponto. Quando um galho chega ao alvo,
 * volta-se pelos pais ate o inicio. O RRT e aleatorio: o caminho muda a cada
 * execucao e NAO e necessariamente o mais curto.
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
/*  3) PARAMETROS DO RRT                                               */
/* ================================================================== */
#define MAX_ITERACOES       1000000  /* limite de tentativas antes de desistir      */
#define CHANCE_ALVO_PERCENT 10       /* % das vezes em que o ponto sorteado e o alvo */
#define SEMENTE_FIXA        0        /* 0 = muda a cada execucao; outro valor = repete o sorteio */

/* ================================================================== */
/*  4) O ALGORITMO RRT (versao em grade)                               */
/*                                                                     */
/*  A ARVORE e um vetor de nos. Cada no e uma celula do mapa e guarda  */
/*  o INDICE do no pai (o "album de fotos": cada foto diz de qual      */
/*  foto ela nasceu). Como cada celula entra no maximo uma vez, a      */
/*  arvore nunca tem mais que TOTAL_CELULAS nos.                       */
/* ================================================================== */
typedef struct {
    int linha;
    int coluna;
    int pai;      /* indice do no pai no vetor da arvore (-1 = raiz) */
} NoArvore;

/*
 * Entrada : inicio, alvo, e um vetor "caminho" com espaco para TOTAL_CELULAS posicoes
 * Saida   : true se achou. Em "caminho" ficam os numeros das celulas do inicio ao alvo;
 *           "qtd_caminho" = quantas celulas; "nos_na_arvore" = posicoes visitadas
 *           (nos criados); "iteracoes" = quantas tentativas foram feitas.
 */
bool rrt(Posicao inicio, Posicao alvo, int *caminho, int *qtd_caminho,
         int *nos_na_arvore, int *iteracoes) {
    static NoArvore arvore[TOTAL_CELULAS];
    static bool na_arvore[LINHAS][COLUNAS];   /* esta celula ja virou no da arvore? */
    int total_nos = 0;

    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++)
            na_arvore[linha][coluna] = false;

    *qtd_caminho = 0;
    *iteracoes = 0;

    /* A arvore comeca so com o inicio (a raiz) */
    arvore[0].linha = inicio.linha;
    arvore[0].coluna = inicio.coluna;
    arvore[0].pai = -1;
    na_arvore[inicio.linha][inicio.coluna] = true;
    total_nos = 1;

    int indice_final = -1;
    if (inicio.linha == alvo.linha && inicio.coluna == alvo.coluna) indice_final = 0;

    for (int tentativa = 0; tentativa < MAX_ITERACOES && indice_final == -1; tentativa++) {
        (*iteracoes)++;

        /* a) sorteia um ponto do mapa (as vezes, o proprio alvo) */
        int amostra_linha, amostra_coluna;
        if (rand() % 100 < CHANCE_ALVO_PERCENT) {
            amostra_linha  = alvo.linha;
            amostra_coluna = alvo.coluna;
        } else {
            amostra_linha  = rand() % LINHAS;
            amostra_coluna = rand() % COLUNAS;
        }

        /* b) acha o no da arvore mais perto desse ponto */
        int mais_proximo = 0;
        int menor_distancia = INFINITO;
        for (int i = 0; i < total_nos; i++) {
            int dif_linha  = amostra_linha  - arvore[i].linha;
            int dif_coluna = amostra_coluna - arvore[i].coluna;
            int distancia = dif_linha * dif_linha + dif_coluna * dif_coluna;
            if (distancia < menor_distancia) {
                menor_distancia = distancia;
                mais_proximo = i;
            }
        }

        /* c) da UM passo (uma celula, em uma das 4 direcoes) rumo ao ponto */
        int dif_linha  = amostra_linha  - arvore[mais_proximo].linha;
        int dif_coluna = amostra_coluna - arvore[mais_proximo].coluna;
        if (dif_linha == 0 && dif_coluna == 0) continue;   /* a amostra caiu em cima do no */

        int nova_linha  = arvore[mais_proximo].linha;
        int nova_coluna = arvore[mais_proximo].coluna;
        if (abs(dif_linha) >= abs(dif_coluna))             /* anda no eixo em que falta mais */
            nova_linha  += (dif_linha  > 0) ? 1 : -1;
        else
            nova_coluna += (dif_coluna > 0) ? 1 : -1;

        /* d) o passo so vale se for celula livre e ainda fora da arvore */
        if (!celula_livre(nova_linha, nova_coluna)) continue;
        if (na_arvore[nova_linha][nova_coluna])     continue;

        /* e) cresce um galho novo */
        arvore[total_nos].linha  = nova_linha;
        arvore[total_nos].coluna = nova_coluna;
        arvore[total_nos].pai    = mais_proximo;
        na_arvore[nova_linha][nova_coluna] = true;
        total_nos++;

        /* f) o galho novo e o alvo? */
        if (nova_linha == alvo.linha && nova_coluna == alvo.coluna)
            indice_final = total_nos - 1;
    }

    *nos_na_arvore = total_nos;
    if (indice_final == -1) return false;   /* acabaram as tentativas sem chegar ao alvo */

    /* Refaz o caminho: do no final volta pelos pais ate a raiz */
    int quantidade = 0;
    for (int i = indice_final; i != -1; i = arvore[i].pai)
        quantidade++;
    *qtd_caminho = quantidade;

    int i = indice_final;
    for (int posicao = quantidade - 1; posicao >= 0; posicao--) {
        caminho[posicao] = arvore[i].linha * COLUNAS + arvore[i].coluna;
        i = arvore[i].pai;
    }
    return true;
}

/* ================================================================== */
/*  5) MAIN                                                            */
/* ================================================================== */
#define REPETICOES 50   /* o tempo e a MEDIA de varias execucoes (o relogio e pouco preciso) */

int main(void) {
    Posicao inicio, alvo;

    if (!achar_posicao(VALOR_INICIO, &inicio) || !achar_posicao(VALOR_ALVO, &alvo)) {
        printf("Erro: a matriz precisa ter um inicio (%d) e um alvo (%d).\n",
               VALOR_INICIO, VALOR_ALVO);
        return 1;
    }
    srand(SEMENTE_FIXA ? (unsigned) SEMENTE_FIXA : (unsigned) time(NULL));

    printf("Algoritmo: RRT | Mapa %dx%d\n", LINHAS, COLUNAS);
    printf("Inicio: (linha %d, coluna %d)  |  Alvo: (linha %d, coluna %d)\n\n",
           inicio.linha, inicio.coluna, alvo.linha, alvo.coluna);

    int caminho[TOTAL_CELULAS];
    int qtd_caminho = 0, nos_na_arvore = 0, iteracoes = 0;
    bool achou = false;
    int execucoes = 0;

    /* Mede o tempo do planejamento: repete e tira a media.
     * O percurso mostrado abaixo e o da ULTIMA execucao (o RRT e aleatorio). */
    clock_t tempo_inicial = clock();
    while (execucoes < REPETICOES) {
        achou = rrt(inicio, alvo, caminho, &qtd_caminho, &nos_na_arvore, &iteracoes);
        execucoes++;
        if (!achou) break;   /* sem caminho: nao precisa repetir */
    }
    double tempo_ms = 1000.0 * (clock() - tempo_inicial) / CLOCKS_PER_SEC / execucoes;

    imprimir_percurso(achou, caminho, qtd_caminho);

    printf("\nPosicoes visitadas (nos da arvore): %d de %d\n", nos_na_arvore, TOTAL_CELULAS);
    printf("Iteracoes (tentativas de crescer a arvore): %d\n", iteracoes);
    printf("Tempo de execucao: %.4f ms (media de %d execucoes)\n", tempo_ms, execucoes);
    return 0;
}

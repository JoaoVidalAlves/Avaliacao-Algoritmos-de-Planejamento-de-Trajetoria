#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

// ----- INÍCIO DA MATRIZ -----
// Grid de Robótica - C/C++ Matriz 2D (30x30)
// Legenda: Free = 0, Obstacle = 1, Start = 2, Goal = 3

#define ROWS 30
#define COLS 30

const int grid[ROWS][COLS] = {
  { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0 },
  { 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 1 },
  { 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1 },
  { 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0 },
  { 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 1, 1, 1 },
  { 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0 },
  { 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1 },
  { 0, 0, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 1, 0 },
  { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0 },
  { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 1, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 1, 1 },
  { 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 1, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
  { 1, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0 },
  { 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0 },
  { 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0 },
  { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 3, 1 },
  { 1, 0, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }
};
// ----- FIM DA MATRIZ -----

#define LINHAS   ROWS
#define COLUNAS  COLS

// O que cada número da matriz significa
#define VALOR_LIVRE      0
#define VALOR_OBSTACULO  1
#define VALOR_INICIO     2
#define VALOR_ALVO       3

#define TOTAL_CELULAS  (LINHAS * COLUNAS)
#define INFINITO       1000000000   // custo de quem ainda não foi alcançado

// Uma posição na matriz
typedef struct {
    int linha;
    int coluna;
} Posicao;

// ================================================================== 
//   2) FUNÇÕES AUXILIARES                                              
//  ==================================================================

// Procura na matriz a célula com o valor dado (ex.: 2 = início).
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

// A célula existe (está dentro da matriz) e não é parede?
bool celula_livre(int linha, int coluna) 
{
    return linha >= 0 && linha < LINHAS &&
           coluna >= 0 && coluna < COLUNAS &&
           grid[linha][coluna] != VALOR_OBSTACULO;
}

// h: estimativa de passos até o alvo = distância de Manhattan
// Em grade com 4 direções ela nunca exagera, então o A* acha o
// caminho MAIS CURTO.
static int estimativa_ate_alvo(int linha, int coluna, Posicao alvo) 
{
    return abs(linha - alvo.linha) + abs(coluna - alvo.coluna);
}

// ================================================================== 
//  3) FILA DE CANDIDATAS (a "lista aberta", feita com um heap)        
//                                                                     
//  (Fila de Prioridade) sempre atende primeiro a célula com MENOR f.                    
// ==================================================================
typedef struct {
    int numero_celula;   // linha * COLUNAS + coluna 
    int f;               // g + h 
} Candidata;

// Uma célula pode entrar mais de uma vez (quando achamos um caminho
// melhor até ela), e cada célula é inserida no máximo por 4 vizinhos:
// 4 * TOTAL_CELULAS é suficiente. 
static Candidata fila[4 * TOTAL_CELULAS + 1];
static int fila_tamanho;

// Coloca no fim e "sobe" enquanto o f for menor que o do pai.
static void fila_inserir(int numero_celula, int f) 
{
    int posicao = fila_tamanho++;
    fila[posicao].numero_celula = numero_celula;
    fila[posicao].f = f;

    while (posicao > 0) 
    {
        int posicao_pai = (posicao - 1) / 2;
        if (fila[posicao_pai].f <= fila[posicao].f) break;

        Candidata troca = fila[posicao_pai];
        fila[posicao_pai] = fila[posicao];
        fila[posicao] = troca;
        posicao = posicao_pai;
    }
}

// Tira e devolve a candidata de menor f (sempre na posição 0).
static Candidata fila_remover_menor(void) 
{
    Candidata menor_f = fila[0];
    fila[0] = fila[--fila_tamanho];   // a última vai para o topo e "desce"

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

//  ================================================================== 
//   4) O ALGORITMO A*                                                                                                             
//   Entrada : inicio, alvo, e um vetor "caminho" com espaço para        
//             TOTAL_CELULAS posições                                   
//   Saída   : true se achou. Em "caminho" ficam os números das células 
//             do início ao alvo; "qtd_caminho" = quantas células;      
//             "celulas_visitadas" = quantas células foram exploradas.  
//  ================================================================== 
bool astar(Posicao inicio, Posicao alvo, int *caminho, int *qtd_caminho, int *celulas_visitadas) 
{
    // A "ficha" de cada célula, nas mesmas posições [linha][coluna] do mapa.
    //  São static para não estourar a pilha em mapas grandes. 
    static int  passos[LINHAS][COLUNAS];     // g: passos dados desde o início          
    static int  veio_de[LINHAS][COLUNAS];    // número da célula anterior (-1 = nenhuma) 
    static bool visitada[LINHAS][COLUNAS];   // já foi explorada?                       

    // 4 direções: cima, baixo, esquerda, direita
    const int delta_linha[4]  = { -1, 1, 0, 0 };
    const int delta_coluna[4] = { 0, 0, -1, 1 };

    // Prepara as fichas
    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++) {
            passos[linha][coluna] = INFINITO;
            veio_de[linha][coluna] = -1;
            visitada[linha][coluna] = false;
        }

    fila_tamanho = 0;
    *celulas_visitadas = 0;
    *qtd_caminho = 0;

    // O início custa 0 passos e é a primeira candidata
    passos[inicio.linha][inicio.coluna] = 0;
    fila_inserir(inicio.linha * COLUNAS + inicio.coluna,
                 estimativa_ate_alvo(inicio.linha, inicio.coluna, alvo));

    while (fila_tamanho > 0) {
        // a) pega a candidata mais promissora (menor f)
        Candidata atual = fila_remover_menor();
        int linha  = atual.numero_celula / COLUNAS;
        int coluna = atual.numero_celula % COLUNAS;

        // b) se já foi explorada (entrada repetida e antiga), ignora 
        if (visitada[linha][coluna]) continue;
        visitada[linha][coluna] = true;
        (*celulas_visitadas)++;

        // c) chegou no alvo? Refaz o caminho seguindo "veio_de" de trás p/ frente
        if (linha == alvo.linha && coluna == alvo.coluna) 
        {
            int quantidade = 0;
            for (int celula = atual.numero_celula; celula != -1;
                 celula = veio_de[celula / COLUNAS][celula % COLUNAS])
                quantidade++;                              // conta as células
            *qtd_caminho = quantidade;

            int celula = atual.numero_celula;
            for (int i = quantidade - 1; i >= 0; i--) 
            {    // preenche do fim p/ o começo
                caminho[i] = celula;
                celula = veio_de[celula / COLUNAS][celula % COLUNAS];
            }
            return true;
        }

        // d) olha os 4 vizinhos
        for (int direcao = 0; direcao < 4; direcao++) 
        {
            int viz_linha  = linha  + delta_linha[direcao];
            int viz_coluna = coluna + delta_coluna[direcao];

            if (!celula_livre(viz_linha, viz_coluna)) continue;   // fora do mapa ou parede 
            if (visitada[viz_linha][viz_coluna])      continue;   // já explorado 

            int novo_g = passos[linha][coluna] + 1;               // cada passo custa 1 
            if (novo_g < passos[viz_linha][viz_coluna]) 
            {         // achamos um jeito melhor 
                passos[viz_linha][viz_coluna]  = novo_g;
                veio_de[viz_linha][viz_coluna] = linha * COLUNAS + coluna;

                int novo_f = novo_g + estimativa_ate_alvo(viz_linha, viz_coluna, alvo);
                fila_inserir(viz_linha * COLUNAS + viz_coluna, novo_f);
            }
        }
    }

    return false;   // a fila acabou: não existe caminho
}

// ================================================================== 
//  5) IMPRESSÃO E MAIN                                                
// ================================================================== 
static void imprimir_mapa(const char mapa[LINHAS][COLUNAS]) 
{
    for (int linha = 0; linha < LINHAS; linha++) {
        for (int coluna = 0; coluna < COLUNAS; coluna++)
        {
            putchar(mapa[linha][coluna]);
            putchar(' ');
        }
        putchar('\n');
    }
}

int main(void) 
{
    Posicao inicio, alvo;

    if (!achar_posicao(VALOR_INICIO, &inicio) || !achar_posicao(VALOR_ALVO, &alvo)) 
    {
        printf("Erro: a matriz precisa ter um inicio (%d) e um alvo (%d).\n",
               VALOR_INICIO, VALOR_ALVO);
        return 1;
    }

    printf("Inicio: (linha %d, coluna %d)  |  Alvo: (linha %d, coluna %d)\n\n",
           inicio.linha, inicio.coluna, alvo.linha, alvo.coluna);

    int caminho[TOTAL_CELULAS];
    int qtd_caminho, celulas_visitadas;

    clock_t tempo_inicial = clock();
    bool achou = astar(inicio, alvo, caminho, &qtd_caminho, &celulas_visitadas);
    double tempo_ms = 1000.0 * (clock() - tempo_inicial) / CLOCKS_PER_SEC;

    if (!achou) 
    {
        printf("A*: nao existe caminho entre o inicio e o alvo.\n");
        return 0;
    }

    // Desenha: X parede, . livre, S inicio, G alvo, . caminho 
    char mapa[LINHAS][COLUNAS];
    for (int linha = 0; linha < LINHAS; linha++)
        for (int coluna = 0; coluna < COLUNAS; coluna++)
            mapa[linha][coluna] = grid[linha][coluna] == VALOR_OBSTACULO ? 'X' :
                                  grid[linha][coluna] == VALOR_INICIO    ? 'S' :
                                  grid[linha][coluna] == VALOR_ALVO      ? 'G' : '.';

    for (int i = 1; i < qtd_caminho - 1; i++)   // sem sobrescrever S e G
        mapa[caminho[i] / COLUNAS][caminho[i] % COLUNAS] = 'o';

    imprimir_mapa(mapa);

    printf("\nA*: caminho com %d passos | %d celulas visitadas | %.3f ms\n",
           qtd_caminho - 1, celulas_visitadas, tempo_ms);

    printf("Caminho (linha,coluna): ");
    for (int i = 0; i < qtd_caminho; i++)
        printf("(%d,%d)%s", caminho[i] / COLUNAS, caminho[i] % COLUNAS,
               i < qtd_caminho - 1 ? " -> " : "\n");

    return 0;
}
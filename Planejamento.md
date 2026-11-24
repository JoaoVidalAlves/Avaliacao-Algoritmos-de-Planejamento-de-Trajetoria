# Como implementar A* e RRT em C sobre a matriz do Robotics Grid Studio

Guia para resolver a matriz exportada pelo `Gerador_Grid_Robots.html`, com a explicação de cada algoritmo, a **escolha de estruturas de dados (e o porquê)** e um código completo que compila e roda.

---

## 1. O que o gerador entrega

A aba **C/C++** do gerador exporta algo assim:

```c
#define ROWS 20
#define COLS 20
const int grid[ROWS][COLS] = { { 0, 0, 1, ... }, ... };
```

| Valor | Significado |
|---|---|
| `0` | espaço livre |
| `1` | obstáculo |
| `2` | início (S) |
| `3` | alvo (G) |

Os valores podem ser alterados na tela do gerador (campo "Mapeamento de Valores"). Se mudar, ajuste os `#define` no código.

O mapa é uma **grade**: cada célula é um "quarteirão" e o robô anda para o quarteirão vizinho (cima, baixo, esquerda, direita) se ele não estiver bloqueado.

---

## 2. Visão geral: por onde começar

1. Ler a matriz e localizar o `2` (início) e o `3` (alvo).
2. Criar a função `eh_livre(r, c)`: confere se a célula está dentro da matriz e não é obstáculo.
3. Implementar o **A\*** e testar (é determinístico, fácil de depurar).
4. Implementar o **RRT** (aleatório, então cada execução é diferente).
5. Imprimir o mapa com o caminho marcado (`*`) para enxergar o resultado.
6. Comparar os dois: tamanho do caminho, nós explorados, tempo.

Estrutura de arquivos sugerida (ou tudo em um `.c` só, se o trabalho pedir):

```
main.c      -> lê grid, chama os algoritmos, imprime
astar.c/.h  -> astar(...)
rrt.c/.h    -> rrt(...)
```

---

## 3. Escolha das estruturas de dados (resumo)

> Regra de ouro: **em C, prefira arrays (vetores/matrizes) e use índices em vez de ponteiros.** É mais simples, mais rápido e evita vazamento de memória.

| Onde | Melhor escolha | Alternativa | Por quê |
|---|---|---|---|
| **O mapa** | Matriz 2D estática `const int grid[ROWS][COLS]` (como o gerador já exporta) | Matriz alocada com `malloc` | Acesso direto `grid[r][c]` em tempo constante. Mesmo 100x100 são só 40 KB. Use `malloc` apenas se o tamanho for lido em tempo de execução. |
| **Dados por célula no A\*** (`g`, pai, visitado) | **Matrizes paralelas** do mesmo tamanho do mapa | Um `malloc` de struct `Node` por célula | Cada célula tem sua própria "ficha" na posição `[r][c]`. Sem `malloc`, sem `free`, sem esquecer nada. |
| **Lista aberta do A\*** (candidatas a visitar) | **Heap binário (fila de prioridade)** em vetor | Vetor com busca linear do menor `f`; lista encadeada ordenada | Ver seção 3.1. |
| **Lista fechada do A\*** | `bool fechado[ROWS][COLS]` | Lista encadeada | Perguntar "já visitei?" vira uma consulta instantânea. Em lista, seria percorrer tudo. |
| **Pai de cada nó (para refazer o caminho)** | **Índice** `r * COLS + c` guardado em `int pai[ROWS][COLS]` | Ponteiro para o nó pai | Índice é seguro; ponteiro pode ficar inválido (ver árvore do RRT). |
| **Árvore do RRT** | **Vetor de structs** (`malloc` de `max_iter + 2` posições, uma vez só) com campo `pai` como **índice** | Lista encadeada / nós com `malloc` individual e ponteiros | Ver seção 3.2. |
| **Caminho final** | Vetor `int caminho[]` preenchido de trás para frente | Lista encadeada, pilha | Você sabe o tamanho depois de contar os pais; basta preencher de trás para frente e ele já sai na ordem certa. |

### 3.1 Lista aberta: vetor, lista encadeada ou heap?

Pense na lista aberta como a **fila de um pronto-socorro**: toda hora chega gente nova e você sempre atende primeiro o caso mais urgente (menor `f`).

- **Lista encadeada ordenada:** inserir exige percorrer a lista até achar a posição certa. Pegar o menor é fácil (está na frente), mas cada inserção custa O(n). Além disso, cada nó pede um `malloc` e um `free`, o que aumenta o risco de vazamento de memória. **Não recomendo.**
- **Vetor simples com busca linear:** guardar candidatas num vetor e varrer tudo para achar o menor `f`. É o mais fácil de escrever e **funciona bem em grades pequenas (até uns 30x30)**. Bom para a primeira versão.
- **Heap binário:** estrutura que mantém o menor elemento sempre no topo. Inserir e remover custam O(log n). **É a escolha profissional e a que o código abaixo usa.** Em 100x100 a diferença de velocidade é grande.

Detalhe de implementação: no código, a mesma célula pode entrar mais de uma vez no heap (quando se descobre um caminho melhor até ela). Ao tirar do heap, se a célula já estiver em `fechado`, ela é simplesmente ignorada ("remoção preguiçosa"). Isso evita ter que "atualizar" um item dentro do heap. Por isso o heap tem tamanho `4 * ROWS * COLS + 1` (cada célula tem no máximo 4 vizinhos que podem inseri-la).

### 3.2 Árvore do RRT: por que vetor com índice e não lista encadeada com ponteiros?

Imagine a árvore como um **álbum de fotos numerado**: cada foto (nó) diz "fui tirada a partir da foto número X" (o pai). Para voltar ao início, você segue os números de trás para frente.

- **Vetor + índice do pai (recomendado):**
  - Os nós ficam lado a lado na memória.
  - Achar o vizinho mais próximo é só um `for` pelo vetor.
  - Um `malloc` no início (`max_iter + 2` posições) e um `free` no fim.
  - Se você preferir ir crescendo o vetor com `realloc`, **o endereço dos elementos pode mudar**, então guarde o pai como **número (índice)**, nunca como ponteiro. Ponteiro para dentro de um vetor que sofreu `realloc` aponta para lugar nenhum.
- **Lista encadeada / nós soltos com ponteiros:** funciona, mas você precisa percorrer a lista inteira (ponteiro por ponteiro, pior para o cache) para achar o vizinho mais próximo e dar `free` em cada nó. Mais código e mais chance de erro, sem ganho nenhum aqui.
- **Evolução futura (opcional):** para mapas enormes, o "vizinho mais próximo" é o gargalo (O(n) por iteração). Uma **k-d tree** resolve, mas é desnecessária para este trabalho.

### 3.3 Matriz estática ou `malloc`?

- Se `ROWS` e `COLS` são `#define` (como o gerador exporta): **matriz estática**. Mais simples.
- Se o tamanho vem de arquivo ou do usuário: matriz dinâmica. Aloque **um bloco só** (`int *m = malloc(rows * cols * sizeof(int))`, acessando `m[r * cols + c]`) em vez de um `malloc` por linha: é mais rápido e só precisa de um `free`.
- Cuidado: matrizes locais grandes (ex.: 1000x1000 de `int` dentro de uma função) estouram a pilha. No código abaixo as matrizes do A\* são `static` por isso.

---

## 4. Código base: tipos e funções comuns

Cole depois da matriz exportada pelo gerador (a parte `#define ROWS`/`COLS` e `const int grid[...]`). Inclua no topo do arquivo:

```c
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
```

```c
#define LIVRE      0
#define OBSTACULO  1
#define INICIO     2
#define ALVO       3

typedef struct { int r, c; } Ponto;

bool achar_ponto(int valor, Ponto *p) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c] == valor) { p->r = r; p->c = c; return true; }
    return false;
}

bool eh_livre(int r, int c) {
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && grid[r][c] != OBSTACULO;
}
```

---

## 5. A\* (A-Star)

### Ideia em linguagem simples

Você quer ir do ponto S até G. Em cada célula, A\* anota:

- **g** = quantos passos já andei desde S até aqui (custo real);
- **h** = um "chute" de quanto falta até G. Usamos a **distância de Manhattan** (`|r - r_alvo| + |c - c_alvo|`), que é o número de quarteirões em linha reta ignorando os obstáculos;
- **f = g + h** = nota da célula. **Menor nota = mais promissora.**

É como usar um GPS: ele não explora a cidade toda, mas prioriza as ruas que parecem levar mais direto ao destino.

### Passo a passo

1. Coloque o início na lista aberta com `g = 0`.
2. Enquanto a lista aberta não estiver vazia:
   1. Retire a célula de **menor `f`**.
   2. Se ela já foi visitada, ignore.
   3. Marque como visitada.
   4. Se for o alvo, **refaça o caminho seguindo os pais** e termine.
   5. Para cada vizinho livre e não visitado: calcule `novo_g = g_atual + 1`. Se for melhor que o `g` que ele tinha, atualize `g`, `pai` e insira no heap com `f = novo_g + h`.
3. Se a lista esvaziar, **não existe caminho**.

### Por que a heurística precisa ser "honesta"

Manhattan nunca superestima a distância real numa grade com 4 direções. Por isso o A\* **garante o caminho mais curto**. Se um dia permitir diagonais, troque por distância de Chebyshev/octile, senão perde essa garantia.

### Código

```c
/* ============================ A* ============================ */
#define N (ROWS * COLS)
#define INF 1000000000

typedef struct { int idx; int f; } ItemHeap;
static ItemHeap heap[4 * N + 1];
static int heap_tam;

static void heap_push(int idx, int f) {
    int i = heap_tam++;
    heap[i].idx = idx; heap[i].f = f;
    while (i > 0) {
        int pai = (i - 1) / 2;
        if (heap[pai].f <= heap[i].f) break;
        ItemHeap t = heap[pai]; heap[pai] = heap[i]; heap[i] = t;
        i = pai;
    }
}

static ItemHeap heap_pop(void) {
    ItemHeap topo = heap[0];
    heap[0] = heap[--heap_tam];
    int i = 0;
    while (1) {
        int e = 2 * i + 1, d = 2 * i + 2, m = i;
        if (e < heap_tam && heap[e].f < heap[m].f) m = e;
        if (d < heap_tam && heap[d].f < heap[m].f) m = d;
        if (m == i) break;
        ItemHeap t = heap[m]; heap[m] = heap[i]; heap[i] = t;
        i = m;
    }
    return topo;
}

static int heuristica(int r, int c, Ponto alvo) {
    return abs(r - alvo.r) + abs(c - alvo.c);
}

bool astar(Ponto ini, Ponto alvo, int *caminho, int *tam, int *expandidos) {
    static int g[ROWS][COLS];
    static int pai[ROWS][COLS];
    static bool fechado[ROWS][COLS];
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) { g[r][c] = INF; pai[r][c] = -1; fechado[r][c] = false; }

    heap_tam = 0; *expandidos = 0; *tam = 0;
    g[ini.r][ini.c] = 0;
    heap_push(ini.r * COLS + ini.c, heuristica(ini.r, ini.c, alvo));

    while (heap_tam > 0) {
        ItemHeap it = heap_pop();
        int r = it.idx / COLS, c = it.idx % COLS;
        if (fechado[r][c]) continue;
        fechado[r][c] = true;
        (*expandidos)++;

        if (r == alvo.r && c == alvo.c) {
            int n = 0;
            for (int cur = r * COLS + c; cur != -1; cur = pai[cur / COLS][cur % COLS]) n++;
            *tam = n;
            int cur = r * COLS + c;
            for (int i = n - 1; i >= 0; i--) { caminho[i] = cur; cur = pai[cur / COLS][cur % COLS]; }
            return true;
        }
        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d], nc = c + dc[d];
            if (!eh_livre(nr, nc) || fechado[nr][nc]) continue;
            int ng = g[r][c] + 1;
            if (ng < g[nr][nc]) {
                g[nr][nc] = ng;
                pai[nr][nc] = r * COLS + c;
                heap_push(nr * COLS + nc, ng + heuristica(nr, nc, alvo));
            }
        }
    }
    return false;
}
```

---

## 6. RRT (Rapidly-exploring Random Tree)

### Ideia em linguagem simples

Imagine uma **planta crescendo a partir do ponto S**. A cada rodada, você joga uma semente num ponto aleatório do mapa; o galho mais próximo da árvore cresce um passinho em direção àquele ponto (se não bater em parede). Quando um galho chega perto o suficiente do alvo, você volta pelos galhos até o início e tem o caminho.

Diferente do A\*, o RRT **não explora tudo sistematicamente**: ele espalha a árvore pelo espaço livre de forma aleatória. É muito usado em robótica quando o espaço é grande ou contínuo.

### Passo a passo

1. A árvore começa com um único nó: o início.
2. Repita até `max_iter` vezes:
   1. Sorteie um ponto aleatório no mapa. **Em ~10% das vezes sorteie o próprio alvo** (isso puxa a árvore em direção ao objetivo e acelera muito).
   2. Ache o nó da árvore **mais próximo** desse ponto.
   3. Dê um **passo de tamanho fixo** desse nó em direção ao ponto.
   4. Verifique se o trecho entre o nó e o novo ponto **atravessa obstáculo** (`segmento_livre`). Se sim, descarte.
   5. Se estiver livre, adicione o novo nó (com `pai` = índice do nó mais próximo).
   6. Se o novo nó está a menos de `raio_alvo` do alvo e o trecho até o alvo está livre, **conecte e termine**.
3. Se acabaram as iterações, **falhou** (o RRT não garante achar caminho, só "provavelmente" acha se houver iterações suficientes).

### Parâmetros para ajustar (e testar no relatório)

| Parâmetro | Valor inicial | Efeito |
|---|---|---|
| `max_iter` | 5000 a 20000 | Mais iterações = mais chance de achar caminho |
| `passo` | 1.0 (célula) | Passo grande: rápido, mas erra em corredores estreitos. Passo pequeno: preciso, mas lento |
| `raio_alvo` | 1.5 | Distância em que se considera "chegou" |
| prob. de sortear o alvo | 10% | Muito alta vira "ir direto" e trava em paredes; muito baixa vira busca cega |

### Coordenadas

No RRT as posições são `double`: a célula `(r, c)` ocupa o quadrado `[c, c+1) x [r, r+1)`, e o centro dela é `(c + 0.5, r + 0.5)`. Para saber em qual célula um ponto está, basta converter para `int` (`(int)x` é a coluna, `(int)y` é a linha). Atenção: `x` é coluna e `y` é linha.

### Código

```c
/* ============================ RRT ============================ */
typedef struct { double x, y; int pai; } NoRRT;   /* x = coluna, y = linha */

static double rand01(void) { return rand() / (double)RAND_MAX; }

static bool segmento_livre(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1, dy = y2 - y1;
    double dist = sqrt(dx * dx + dy * dy);
    int passos = (int)ceil(dist / 0.25);
    if (passos < 1) passos = 1;
    for (int i = 0; i <= passos; i++) {
        double t = (double)i / passos;
        int c = (int)(x1 + dx * t);
        int r = (int)(y1 + dy * t);
        if (!eh_livre(r, c)) return false;
    }
    return true;
}

bool rrt(Ponto ini, Ponto alvo, int max_iter, double passo, double raio_alvo,
         NoRRT *arvore, int *n, int *idx_final) {
    double gx = alvo.c + 0.5, gy = alvo.r + 0.5;
    arvore[0].x = ini.c + 0.5; arvore[0].y = ini.r + 0.5; arvore[0].pai = -1;
    *n = 1;

    for (int it = 0; it < max_iter; it++) {
        double sx, sy;
        if (rand01() < 0.10) { sx = gx; sy = gy; }
        else { sx = rand01() * COLS; sy = rand01() * ROWS; }

        int viz = 0; double melhor = 1e18;
        for (int i = 0; i < *n; i++) {
            double dx = arvore[i].x - sx, dy = arvore[i].y - sy;
            double d2 = dx * dx + dy * dy;
            if (d2 < melhor) { melhor = d2; viz = i; }
        }
        double ax = arvore[viz].x, ay = arvore[viz].y;
        double dx = sx - ax, dy = sy - ay, d = sqrt(dx * dx + dy * dy);
        if (d < 1e-9) continue;
        double nx, ny;
        if (d <= passo) { nx = sx; ny = sy; }
        else { nx = ax + dx / d * passo; ny = ay + dy / d * passo; }

        if (!segmento_livre(ax, ay, nx, ny)) continue;
        arvore[*n].x = nx; arvore[*n].y = ny; arvore[*n].pai = viz;
        (*n)++;

        double ex = gx - nx, ey = gy - ny;
        if (sqrt(ex * ex + ey * ey) <= raio_alvo && segmento_livre(nx, ny, gx, gy)) {
            arvore[*n].x = gx; arvore[*n].y = gy; arvore[*n].pai = *n - 1;
            *idx_final = *n; (*n)++;
            return true;
        }
    }
    return false;
}
```

---

## 7. `main` de exemplo (lê o grid, roda os dois e imprime)

```c
/* ============================ Impressão ============================ */
static void imprimir(char mapa[ROWS][COLS]) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) putchar(mapa[r][c]);
        putchar('\n');
    }
}

static void mapa_base(char mapa[ROWS][COLS]) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            mapa[r][c] = grid[r][c] == OBSTACULO ? '#' : grid[r][c] == INICIO ? 'S' :
                         grid[r][c] == ALVO ? 'G' : '.';
}

int main(void) {
    srand((unsigned)time(NULL));
    Ponto ini, alvo;
    if (!achar_ponto(INICIO, &ini) || !achar_ponto(ALVO, &alvo)) {
        printf("Grid sem inicio (2) ou alvo (3)!\n");
        return 1;
    }

    /* ---- A* ---- */
    int caminho[N], tam, expandidos;
    char mapa[ROWS][COLS];
    if (astar(ini, alvo, caminho, &tam, &expandidos)) {
        mapa_base(mapa);
        for (int i = 1; i < tam - 1; i++) mapa[caminho[i] / COLS][caminho[i] % COLS] = '*';
        printf("A*: caminho com %d passos, %d celulas expandidas\n", tam - 1, expandidos);
        imprimir(mapa);
    } else printf("A*: sem caminho\n");

    /* ---- RRT ---- */
    int max_iter = 20000;
    NoRRT *arvore = malloc((max_iter + 2) * sizeof(NoRRT));
    int n, fim;
    if (rrt(ini, alvo, max_iter, 1.0, 1.5, arvore, &n, &fim)) {
        mapa_base(mapa);
        int tam_rrt = 0;
        for (int i = fim; i != -1; i = arvore[i].pai) {
            tam_rrt++;
            int pai = arvore[i].pai;
            if (pai != -1) {
                double dx = arvore[i].x - arvore[pai].x, dy = arvore[i].y - arvore[pai].y;
                int passos = (int)ceil(sqrt(dx*dx+dy*dy) / 0.25);
                for (int k = 0; k <= passos; k++) {
                    int c = (int)(arvore[pai].x + dx * k / passos);
                    int r = (int)(arvore[pai].y + dy * k / passos);
                    if (mapa[r][c] == '.') mapa[r][c] = '*';
                }
            }
        }
        printf("\nRRT: %d nos na arvore, %d waypoints no caminho\n", n, tam_rrt);
        imprimir(mapa);
    } else printf("\nRRT: falhou em %d iteracoes\n", max_iter);
    free(arvore);
    return 0;
}
```

Compilar e rodar:

```bash
gcc busca.c -o busca -lm
./busca
```

(`-lm` é necessário por causa de `sqrt`/`ceil` da `math.h`.)

Exemplo de saída num grid 20x20 com paredes (`#` obstáculo, `*` caminho, `S` início, `G` alvo):

```
A*: caminho com 38 passos, 125 celulas expandidas
S*********..........
........#*..........
.#####..#**#######..
.....#..#.*******#..
...
```

Repare que o A\* sempre dá o caminho mais curto e idêntico a cada execução, enquanto o RRT dá caminhos diferentes (e mais tortos) a cada rodada.

---

## 8. A\* vs RRT: o que comparar no relatório

| | A\* | RRT |
|---|---|---|
| Acha caminho se ele existir? | Sim, sempre | Não garantido (probabilístico) |
| Caminho é o mais curto? | Sim (com heurística admissível) | Não, costuma ser irregular |
| Mesmo resultado a cada execução? | Sim | Não (depende do `rand`) |
| Estrutura central | Heap + matrizes de `g`/pai/visitado | Vetor de nós com pai por índice |
| Memória | Proporcional ao nº de células | Proporcional ao nº de iterações |
| Melhor uso | Grades discretas, caminho ótimo | Espaços grandes/contínuos, robôs com muitas dimensões |

Métricas fáceis de medir: tamanho do caminho, nº de células expandidas (A\*) / nós criados (RRT) e tempo (`clock()` da `time.h`). Para o RRT, rode várias vezes (ex.: 20) e use a média, já que cada execução varia.

---

## 9. Erros comuns (e como evitar)

- **Confundir linha/coluna:** `grid[r][c]` é linha primeiro. No RRT `x` é coluna e `y` é linha.
- **Esquecer de checar limites** antes de acessar `grid[nr][nc]` (sempre use `eh_livre`).
- **Não marcar `fechado`** no A\*: o algoritmo reexpande células e fica lento ou entra em loop.
- **Heurística errada** (ex.: multiplicada por um fator grande): perde-se o caminho ótimo.
- **RRT atravessando parede:** acontece quando só se testa o ponto final do passo. Teste o segmento inteiro.
- **Ponteiro para vetor com `realloc`:** guarde índices.
- **`srand` dentro de loop:** chame só uma vez no início do `main`.
- **Vazamento de memória:** todo `malloc` precisa de um `free`. Rode com `valgrind` ou `-fsanitize=address` para conferir.
- **Matriz grande na pilha:** use `static` ou `malloc` para 100x100 ou maiores.

---

## 10. Possíveis extensões

- Permitir **8 direções** (diagonais) no A\* com custo `1.414` nas diagonais (troque `int` por `double` e use a heurística octile).
- **RRT\***: versão que refaz ligações para melhorar o caminho a cada iteração.
- **Suavizar** o caminho do RRT (remover waypoints desnecessários testando `segmento_livre` entre pontos mais distantes).
- Exportar o resultado como CSV e visualizar no gerador/p5.js.

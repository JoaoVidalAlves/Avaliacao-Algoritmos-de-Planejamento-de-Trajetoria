# Avaliacao: Algoritmos de Planejamento de Trajetoria

## *Algoritomos escolhidos*

* Algoritmo A* (A-Star) -> https://github.com/BigZaphod/AStar
* Rapidly-exploring Random Tree (RRT) -> https://github.com/nikhilchandak/Rapidly-Exploring-Random-Trees


## Requisitos da Entrega

Para cada algoritmo implementado, o estudante devera apresentar:

* Pesquisa e fundamentacao teorica, contendo uma explicacao detalhada do algoritmo, explicando abase geral do algoritmo, qual o passo a passo sugerido pelo algoritmo e as principais caracterısticas.

* Detalhamento da implementacao, focando no codigo em C que implementa o codigo. Explicando as principais etapas, funcoes e estruturas de dados utilizadas.

* Codigo-fonte da solucao, sendo esta devidamente organizada e comentada.

---
## Algoritmo A* (A-Star)

*Formula de avaliação* 

*f(n) = g(n) + h(n)*

##### g(n): custo real acumulado do nó inicial até o nó atual n.
##### h(n): função heurística que estima o custo de n até o destino (ex.: distância de Manhattan ou euclidiana em grades).
##### f(n): custo total estimado do caminho passando por n.

---
## Como funciona

1. Inicialização: insere o nó inicial na lista aberta (candidatos a explorar, geralmente ordenados pelo menor f(n)) e mantém uma lista fechada com os nós já avaliados.
2. Seleção: retira da lista aberta o nó com o menor valor de f(n) e o move para a lista fechada.
3. Expansão: calcula g, h e f para os vizinhos acessíveis. Se um vizinho oferecer um custo g menor por um novo caminho, atualiza seu custo e seu nó anterior.
4. Encerramento: repete o processo até alcançar o objetivo (reconstruindo o caminho de volta pelos nós anteriores) ou até a lista aberta esvaziar sem solução.
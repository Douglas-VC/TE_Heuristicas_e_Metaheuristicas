# Estratégia de Reparo Adaptativa Aplicada a Metaheurísticas Populacionais para o Problema da Mochila Multidimensional

Este repositório contém a implementação e os experimentos desenvolvidos para o trabalho final da disciplina de **Heurísticas e Metaheurísticas** do Departamento de Ciência da Computação da **UFMG**.

O projeto investiga o **Problema da Mochila Multidimensional (PMM)** e propõe uma nova estratégia de reparo (RO4) para lidar com soluções inviáveis em algoritmos populacionais.

## Resumo do Projeto

O Problema da Mochila Multidimensional (MKP) é um problema NP-Difícil onde o objetivo é selecionar um subconjunto de itens que maximize o valor total, respeitando múltiplas restrições de capacidade (peso, volume, tempo, etc.).

A principal contribuição deste trabalho é a proposta do **Reparo Dinâmico (RO4)**, uma abordagem "holística-dinâmica" que recalcula a eficiência dos itens a cada passo de remoção/adição, considerando o excesso de capacidade em todas as dimensões violadas simultaneamente.

### Autores
* Daniel Schlickmann Bastos
* Douglas Viana Coutinho
* Maria Fernanda Oliveira Guimarães
* Rafael Amauri Diniz Augusto

---

## Metodologia

O estudo compara o desempenho de duas metaheurísticas base acopladas a três operadores de reparo distintos (totalizando 6 combinações de algoritmos).

### Metaheurísticas
1.  **Algoritmo Genético (AG):** Baseado na abordagem clássica de Chu e Beasley (1998).
2.  **Hybrid Binary Differential Evolution (HBDE):** Baseado na abordagem de He et al. (2021).

### Operadores de Reparo
Como as metaheurísticas frequentemente geram soluções que violam as restrições, utilizamos operadores de reparo para restaurar a viabilidade:

| Operador | Tipo | Descrição |
| :--- | :--- | :--- |
| **RO1** | *Controle* | **Chu & Beasley (1998):** Baseado em relaxação linear (LP). Calcula "preços-sombra" (*shadow prices*) uma única vez no início. É estático, mas considera todas as dimensões. |
| **RO3** | *Controle* | **He et al. (2021):** Abordagem gulosa (*greedy*). Foca apenas na dimensão mais violada no momento. |
| **RO4** | *Proposta* | **Reparo Dinâmico Holístico:** Recalcula a penalidade e eficiência de cada item dinamicamente a cada inserção/remoção. Considera o excesso de capacidade ($EX_d$) ou capacidade restante ($CR_d$) de todas as dimensões. |

---

## Resultados Experimentais

Os algoritmos foram validados utilizando instâncias da **OR-Library** (Beasley, 1990): `mknapcb3` (5 restrições), `mknapcb5` (10 restrições) e `mknapcb7` (30 restrições).

### Principais Conclusões
* **Qualidade da Solução:** O operador proposto (**RO4**) superou consistentemente o RO3 e foi competitivo ou superior ao RO1, especialmente em instâncias com maior número de restrições (ex: 30 dimensões).
* **Robustez:** O RO4 apresentou menor desvio padrão nas soluções encontradas, indicando maior estabilidade.
* **Custo Computacional:** O RO4 possui maior custo computacional devido aos recálculos constantes. O impacto é mais severo no HBDE (78% do tempo total de execução), tornando-o mais indicado para cenários onde a qualidade da solução é prioritária sobre o tempo de execução.

---

## Referências

* **[Beasley 1990]** Beasley, J. E. (1990). OR-Library: Distributing test problems by electronic mail. *Journal of the Operational Research Society*, 41:1069-1072.
* **[Cacchiani et al. 2022]** Cacchiani, V., Iori, M., Locatelli, A., & Martello, S. (2022). Knapsack problems - An overview of recent advances. Part II: Multiple, multidimensional, and quadratic knapsack problems. *Computers and Operations Research*, 143:105693.
* **[Chu and Beasley 1998]** Chu, P. C., & Beasley, J. E. (1998). A genetic algorithm for the multidimensional knapsack problem. *Journal of Heuristics*, 4(1):63-86.
* **[Dantas 2016]** Dantas, B. d. A. (2016). *Metaheurísticas para o problema da mochila multidimensional*. Tese de Doutorado, Universidade Federal de Mato Grosso do Sul, Campo Grande, MS, Brazil.
* **[Fréville 2004]** Fréville, A. (2004). The multidimensional 0-1 knapsack problem: An overview. *European Journal of Operational Research*, 155(1):1-21.
* **[He et al. 2021]** He, Y., Zhang, X., Li, W., Wang, J., & Li, N. (2021). An efficient binary differential evolution algorithm for the multidimensional knapsack problem. *Engineering with Computers*, 37(1):745-761.
* **[Kellerer et al. 2004]** Kellerer, H., Pferschy, U., & Pisinger, D. (2004). *Multidimensional Knapsack Problems*. Springer Berlin Heidelberg.
* **[Kong and Tian 2006]** Kong, M., & Tian, P. (2006). Apply the particle swarm optimization to the multidimensional knapsack problem. In *Artificial Intelligence and Soft Computing - ICAISC 2006* (pp. 1140-1149). Springer Berlin Heidelberg.
* **[Raidl 1998]** Raidl, G. (1998). An improved genetic algorithm for the multiconstrained 0-1 knapsack problem. In *1998 IEEE International Conference on Evolutionary Computation Proceedings* (pp. 207-211).

# Compilador C-Minus

Integrantes: Guilherme Rozenblat e Leonardo Valladares

Relatório final completo, Etapas 1, 2, 3 e 4 (Entrega 3): [Compilador C-Minus Final](trabalho-compiladores-compilador-c-minus.pdf)

Relatório Etapas 1 e 2 (Entrega 2): [Compilador C-Minus: analisadores léxico e sintático](trabalho-compiladores-analisadores-lexico-e-sintatico.pdf)

Relatório da Etapa 1 (Entrega 1): [Analisador léxico C-Minus](Analisador%20L%C3%A9xico%20C-Minus%20%281%29.pdf)

Em cada pasta, `make` compila e `make passos` mostra as etapas da análise no console.

## Etapa 1: analisador léxico

```sh
cd etapa1-analisador-lexico
make
make passos
```

## Etapa 2: analisador sintático

LL(1) de expressões:

```sh
cd etapa2-analisador-sintatico/parte1-ll1
make
make passos
```

C-Minus com Bison:

```sh
cd etapa2-analisador-sintatico/parte2-yacc
make
make passos
```

## Etapa 3: analisador semântico

```sh
cd etapa3-analisador-semantico
make
make passos
```

## Etapa 4: geração de código MIPS

```sh
cd etapa4-geracao-de-codigo
make
make passos
```

Gerar o código de um programa e rodar no SPIM:

```sh
./cminus testes/validos/soma.cm
spim -quiet -file testes/validos/soma.txt
```

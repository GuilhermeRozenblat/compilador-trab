CFLAGS = -Wall

FONTES = codigo/main.c codigo/util.c codigo/error.c codigo/symtab.c codigo/analyze.c codigo/cgen.c codigo/cminus.tab.c codigo/lex.yy.c
CABECALHOS = codigo/globals.h codigo/util.h codigo/scan.h codigo/parse.h codigo/error.h codigo/symtab.h codigo/analyze.h codigo/cgen.h

.PHONY: all testar executar passos limpar

all: cminus

# o cminus.tab.h precisa existir antes de compilar o lexico
codigo/cminus.tab.c codigo/cminus.tab.h: codigo/cminus.y
	bison -d -v -o codigo/cminus.tab.c codigo/cminus.y

codigo/lex.yy.c: codigo/cminus.l codigo/cminus.tab.h
	flex -o $@ codigo/cminus.l

cminus: $(FONTES) $(CABECALHOS)
	$(CC) $(CFLAGS) -o $@ $(FONTES)

# compila os testes, grava as saidas e confere o retorno (0 valido, 1 invalido)
testar: cminus
	@falhas=0; \
	for arquivo in testes/validos/*.cm; do \
		nome=`basename $$arquivo .cm`; \
		./cminus $$arquivo saidas/$$nome.mips.txt > saidas/$$nome.txt; \
		if [ $$? -ne 0 ]; then echo "FALHOU: $$nome devia ser valido"; falhas=1; else echo "valido    $$arquivo"; fi; \
	done; \
	for arquivo in testes/invalidos/*.cm; do \
		nome=`basename $$arquivo .cm`; \
		./cminus $$arquivo saidas/$$nome.mips.txt > saidas/$$nome.txt; \
		if [ $$? -ne 1 ]; then echo "FALHOU: $$nome devia ser invalido"; falhas=1; else echo "invalido  $$arquivo"; fi; \
	done; \
	if [ $$falhas -eq 0 ]; then echo "todos os testes passaram"; else exit 1; fi

# roda no SPIM os testes que tem .in e compara com o .out
executar: testar
	@falhas=0; \
	for entrada in testes/validos/*.in; do \
		nome=`basename $$entrada .in`; \
		spim -quiet -file saidas/$$nome.mips.txt < $$entrada > saidas/$$nome.exec.txt; \
		if diff -q saidas/$$nome.exec.txt testes/validos/$$nome.out > /dev/null; then echo "confere   $$nome"; else echo "FALHOU: $$nome"; falhas=1; fi; \
	done; \
	if [ $$falhas -eq 0 ]; then echo "todas as execucoes conferem"; else exit 1; fi

# roda os exemplos com as etapas no console
passos: cminus
	@for arquivo in testes/validos/*.cm testes/invalidos/*.cm; do \
		./cminus --passos $$arquivo saidas/`basename $$arquivo .cm`.mips.txt; \
		echo; \
	done

limpar:
	rm -f cminus

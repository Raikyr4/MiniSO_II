# ========================================================================
#                    SMART HOME OS - Makefile
# ========================================================================

# Compilador e flags
CC = gcc
CFLAGS = -Wall -Wextra -pthread -std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LDFLAGS = -pthread -lrt -lm

# Nome do executável
TARGET = smarthome_os

# Arquivos fonte
SOURCES = main.c tasks.c ipc.c logger.c ui.c config.c utils.c auth.c

# Arquivos objeto
OBJECTS = $(SOURCES:.c=.o)

# Arquivos de cabeçalho
HEADERS = smarthome_os.h

# Arquivos de configuração e log
CONFIG = config.txt
LOG = log.txt

# ========================================================================
# Regras de compilação
# ========================================================================

# Regra padrão
all: $(TARGET)

# Compilação do executável
$(TARGET): $(OBJECTS)
	@echo "Linkando $(TARGET)..."
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Compilação concluída com sucesso!"

# Compilação dos arquivos objeto
%.o: %.c $(HEADERS)
	@echo "Compilando $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# ========================================================================
# Regras de limpeza
# ========================================================================

# Limpa arquivos objeto e executável
clean:
	@echo "Removendo arquivos compilados..."
	rm -f $(OBJECTS) $(TARGET)
	@echo "Limpeza concluída!"

# Limpa tudo, incluindo logs e configuração
cleanall: clean
	@echo "Removendo arquivos de log e configuração..."
	rm -f $(LOG) $(CONFIG)
	@echo "Limpeza completa concluída!"

# ========================================================================
# Regras de execução
# ========================================================================

# Executa o programa
run: $(TARGET)
	@echo "Executando $(TARGET)..."
	@echo ""
	./$(TARGET)

# Executa com valgrind para detectar vazamentos de memória
valgrind: $(TARGET)
	@echo "Executando com valgrind..."
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TARGET)

# ========================================================================
# Regras de instalação
# ========================================================================

# Instala o programa no sistema (requer sudo)
install: $(TARGET)
	@echo "Instalando $(TARGET)..."
	sudo cp $(TARGET) /usr/local/bin/
	@echo "Instalação concluída!"

# Remove o programa do sistema (requer sudo)
uninstall:
	@echo "Removendo $(TARGET)..."
	sudo rm -f /usr/local/bin/$(TARGET)
	@echo "Remoção concluída!"

# ========================================================================
# Regras auxiliares
# ========================================================================

# Exibe o log
log:
	@if [ -f $(LOG) ]; then \
		echo "=== ARQUIVO DE LOG ==="; \
		cat $(LOG); \
	else \
		echo "Arquivo de log não encontrado."; \
	fi

# Exibe a configuração
config:
	@if [ -f $(CONFIG) ]; then \
		echo "=== ARQUIVO DE CONFIGURAÇÃO ==="; \
		cat $(CONFIG); \
	else \
		echo "Arquivo de configuração não encontrado."; \
	fi

# Exibe informações sobre o projeto
info:
	@echo "=========================================="
	@echo "         SMART HOME OS v1.0"
	@echo "=========================================="
	@echo "Compilador:  $(CC)"
	@echo "Flags:       $(CFLAGS)"
	@echo "Executável:  $(TARGET)"
	@echo "Arquivos:    $(SOURCES)"
	@echo "=========================================="

# Cria um arquivo compactado do projeto
dist: cleanall
	@echo "Criando arquivo de distribuição..."
	tar -czf smarthome_os.tar.gz *.c *.h Makefile README.md
	@echo "Arquivo criado: smarthome_os.tar.gz"

# Verifica a sintaxe sem compilar
check:
	@echo "Verificando sintaxe dos arquivos..."
	$(CC) $(CFLAGS) -fsyntax-only $(SOURCES)
	@echo "Verificação concluída!"

# ========================================================================
# Regras especiais
# ========================================================================

# Força recompilação completa
rebuild: clean all

# Marca regras que não geram arquivos
.PHONY: all clean cleanall run valgrind install uninstall log config info dist check rebuild

# Evita remoção de arquivos intermediários
.PRECIOUS: %.o

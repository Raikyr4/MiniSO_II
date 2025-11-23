# 🚀 GUIA RÁPIDO - Smart Home OS

## ⚡ Início Rápido (3 passos)

### 1️⃣ Descompactar
```bash
tar -xzf smarthome_os_completo.tar.gz
cd smarthome_os
```

### 2️⃣ Compilar
```bash
make
```

### 3️⃣ Executar
```bash
./smarthome_os
```

## 📋 Menu Principal

Após executar, você verá estas opções:

```
[1] Status do Sistema       → Ver tarefas e estatísticas
[2] Painel de Segurança     → Controlar alarme e sensores
[3] Controle de Clima       → Temperatura e HVAC
[4] Gerenciamento de Energia → Consumo, bateria e solar
[5] Controle de Iluminação  → Luzes dos cômodos
[6] Visualizar Logs         → Histórico de eventos
[7] Configurações           → Parâmetros do sistema
[0] Sair                    → Encerrar com segurança
```

## 🎯 Demonstração

O sistema funciona automaticamente! Observe:

- 🔒 **Segurança**: Monitora sensores constantemente
- 🌡️ **Clima**: Ajusta temperatura automaticamente
- ⚡ **Energia**: Calcula consumo e geração solar em tempo real
- 💡 **Luzes**: Liga automaticamente à noite

## 📂 Estrutura de Arquivos

```
📦 Projeto SmartHome OS
├── 📄 main.c              - Núcleo do sistema
├── 📄 tasks.c             - 6 tarefas concorrentes
├── 📄 ipc.c               - Comunicação entre tarefas
├── 📄 logger.c            - Sistema de log
├── 📄 ui.c                - Interface colorida
├── 📄 config.c            - Configurações
├── 📄 utils.c             - Funções auxiliares
├── 📄 smarthome_os.h      - Cabeçalho principal
├── 📄 Makefile            - Compilação automática
├── 📖 README.md           - Documentação completa
├── 📊 RELATORIO.md        - Relatório técnico
├── ⚙️ config_exemplo.txt  - Configuração de exemplo
└── 📋 log_exemplo.txt     - Log de exemplo

📦 Gerados na execução:
├── config.txt            - Configuração do sistema
└── log.txt               - Arquivo de log
```

## 🔧 Comandos Úteis

```bash
# Compilar
make

# Limpar e recompilar
make rebuild

# Ver informações do projeto
make info

# Ver logs gerados
make log

# Ver configuração
make config

# Criar distribuição
make dist
```

## ⚙️ Configuração

Edite `config.txt` para ajustar:

```ini
SENSOR_CHECK_INTERVAL=2000      # Frequência de sensores (ms)
SECURITY_CHECK_INTERVAL=1500    # Verificação de segurança (ms)
AUTO_LIGHT_TIMEOUT=300          # Timeout de luzes (segundos)
ALARM_TIMEOUT=120               # Duração do alarme (segundos)
TARGET_TEMPERATURE=22.0         # Temperatura desejada (°C)
MAX_ENERGY_USAGE=3000           # Limite de energia (W)
```

## 📊 Conceitos de SO Implementados

✅ **6 Tarefas Concorrentes** (pthreads)
- 4 periódicas + 2 reativas

✅ **Escalonamento Cooperativo**
- Com prioridades (LOW → CRITICAL)

✅ **IPC** (Inter-Process Communication)
- Fila de mensagens + Mutex + Semáforos

✅ **Memória Compartilhada**
- Estado global do sistema

✅ **Sistema de Arquivos**
- Configuração (leitura) + Log (escrita)

## 🎨 Interface Visual

O sistema usa:
- 🌈 Cores ANSI para melhor visualização
- 📊 Barras de progresso animadas
- ✨ Símbolos Unicode intuitivos
- 🎯 Layout organizado e limpo

## 🐛 Solução de Problemas

**Erro de compilação?**
```bash
make clean
make
```

**Memória compartilhada órfã?**
```bash
ipcs -m              # Ver segmentos
ipcrm -m [ID]        # Remover segmento específico
```

**Terminal sem cores?**
```bash
export TERM=xterm-256color
```

## 📞 Informações

- **Linguagem**: C (C11)
- **SO**: Linux (Ubuntu 24.04)
- **Bibliotecas**: pthread, semaphore, math
- **Linha de Código**: ~2000 linhas
- **Módulos**: 7 arquivos .c + 1 header

## 🏆 Recursos Extras Implementados

🌟 Interface visual avançada com cores
🌟 Simulação realista de sensores
🌟 Ciclo dia/noite para energia solar
🌟 Logs detalhados com múltiplos níveis
🌟 Tratamento robusto de erros
🌟 Shutdown seguro com cleanup completo
🌟 Documentação completa e profissional

## 📖 Para Mais Informações

Consulte:
- `README.md` - Documentação completa
- `RELATORIO.md` - Relatório técnico detalhado
- `log.txt` - Logs de execução em tempo real

---

**Smart Home OS** - Sistema Operacional de Automação Residencial 🏠✨

Desenvolvido para demonstrar conceitos de Sistemas Operacionais II

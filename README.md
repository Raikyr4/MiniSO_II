# 🏠 Smart Home OS

Mini sistema operacional em espaço de usuário que coordena segurança, climatização, energia e iluminação de uma residência inteligente enquanto demonstra na prática os principais conceitos de Sistemas Operacionais II.

## 📚 Sumário
- [Visão Geral](#visão-geral)
- [Principais Recursos](#principais-recursos)
- [Requisitos e Preparação](#requisitos-e-preparação)
- [Como Compilar](#como-compilar)
- [Formas de Execução](#formas-de-execução)
  - [Demonstração Automática](#demonstração-automática)
  - [Fluxo Manual de Validação](#fluxo-manual-de-validação)
- [Menu Principal e Funcionalidades](#menu-principal-e-funcionalidades)
- [Arquitetura do Sistema](#arquitetura-do-sistema)
  - [Tarefas Concorrentes](#tarefas-concorrentes)
  - [Comunicação e Sincronização](#comunicação-e-sincronização)
  - [Estrutura de Arquivos](#estrutura-de-arquivos)
- [Configuração e Logs](#configuração-e-logs)
- [Conceitos de SO Cobertos](#conceitos-de-so-cobertos)
- [Comandos Úteis do Makefile](#comandos-úteis-do-makefile)
- [Limitações Conhecidas](#limitações-conhecidas)

---

## Visão Geral
O Smart Home OS é executado como um processo único em espaço de usuário, mas se comporta como um “mini kernel” capaz de:
- Gerenciar tarefas concorrentes com prioridades e periodicidade definidas.
- Sincronizar threads por meio de mutexes e semáforos.
- Compartilhar estado entre os módulos por meio de memória compartilhada.
- Registrar eventos críticos e de auditoria em um arquivo de log.
- Oferecer uma interface textual rica que permite operar todos os subsistemas da casa.

O núcleo é escrito em **C (padrão C11)** e utiliza as bibliotecas **pthread**, **rt** e **math**. Toda a interação acontece em um terminal com suporte a cores ANSI.

---

## Principais Recursos
- 🔐 **Segurança** – Monitoramento de portas/janelas, alarme, tentativas de intrusão e controle de acesso por usuários autenticados.
- 🌡️ **Climatização** – Ajuste de temperatura alvo, modos ECO/Turbo, controle manual do HVAC e acompanhamento de consumo energético.
- ⚡ **Energia** – Auditoria de consumo por subsistema, gerenciamento de bateria, simulação de geração solar e modo de economia.
- 💡 **Iluminação** – Controle individual de ambientes com brilho ajustável, automação contextual e integração com o painel de energia.
- 👥 **Autenticação** – Login com perfis `admin`, `operador` e `convidado`, cada um com permissões distintas.
- 🤖 **Demonstração guiada** – Fluxo automático que percorre todas as funcionalidades e mostra o sistema reagindo em tempo real.

---

## Requisitos e Preparação
| Item | Versão mínima | Observações |
|------|---------------|-------------|
| Sistema Operacional | Distribuição Linux compatível com POSIX | Testado em Ubuntu 24.04 LTS |
| Compilador | GCC com suporte a C11 | `gcc --version` deve exibir 4.9 ou superior |
| Ferramentas | `make`, `tar` (opcional) | Makefile fornece alvos úteis |
| Bibliotecas | `pthread`, `rt`, `m` | Já inclusas em distribuições Linux padrão |
| Terminal | Suporte a ANSI/UTF-8 | Necessário para ícones e cores |

Instale os pacotes essenciais (caso ainda não possua):
```bash
sudo apt-get update
sudo apt-get install build-essential gcc make
```

---

## Como Compilar
A raiz do projeto contém um Makefile completo:
```bash
make          # compila todos os módulos
make clean    # remove artefatos (*.o, binários)
make rebuild  # limpa e recompila do zero
```
O binário gerado é `./smarthome_os`.

---

## Formas de Execução
### Demonstração Automática
Para assistir a um roteiro completo controlado pelo próprio sistema:
```bash
./smarthome_os --demo
# ou
./smarthome_os
# → [9] Executar demonstração guiada
```
A demonstração loga como administrador, percorre os oito painéis interativos, aciona sensores, altera consumos e restaura o estado original, exibindo mensagens explicativas em cada etapa.

### Fluxo Manual de Validação
Execute o binário normalmente e siga o roteiro abaixo (também descrito no relatório técnico):
1. **Compilar e iniciar** – `make && ./smarthome_os`; autentique-se com `admin/admin123`. O login limita tentativas e registra auditoria.
2. **Status geral `[1]`** – Observe uptime, consumo consolidado e a tabela de tarefas com ícones e Δt. Reabra após interações para ver atualizações.
3. **Painel de segurança `[2]`** – Arme o sistema, abra a porta frontal para disparar o alarme e registre tentativas inválidas antes de normalizar o perímetro.
4. **Climatização `[3]`** – Ajuste temperatura alvo, habilite HVAC, experimente modos Eco/Turbo e verifique o impacto energético calculado pela tarefa periódica.
5. **Energia `[4]`** – Ative o modo economia, execute auditoria, conecte/desconecte carga pesada e alterne a conexão à rede para testar bateria e alertas.
6. **Iluminação `[5]`** – Ligue/desligue cômodos e ajuste brilho conferindo o reflexo no painel de energia.
7. **Logs `[6]`** – Visualize as 20 entradas mais recentes para confirmar o registro das ações anteriores.
8. **Gerenciamento de tarefas `[7]`** – Pause e retome uma tarefa (ex.: Climate Control) para ver o estado “PAUSADA” e o Δt congelado.
9. **Trocar usuário `[8]`** – Acesse um perfil convidado, com menus em modo leitura, e retorne ao administrador para encerrar com segurança (`[0]`).

Esse roteiro cobre autenticação, tarefas periódicas e reativas, IPC via fila de mensagens, sincronização, uso de arquivos e interação completa.

---

## Menu Principal e Funcionalidades
```
[1] Status do Sistema      – Resumo do estado global, consumo e threads
[2] Painel de Segurança    – Armamento, sensores, eventos e alarmes
[3] Controle de Climatização – Alvos térmicos, modos e ventilação
[4] Gerenciamento de Energia – Auditoria, bateria, modo Eco e cargas
[5] Controle de Iluminação – Ambientes, intensidade e automações
[6] Visualizar Logs        – Últimos registros formatados
[7] Gerenciar Tarefas      – Pausar/retomar threads, ver Δt
[8] Trocar Usuário         – Logout/login com verificação de permissões
[9] Executar Demonstração  – Passeio automático pelos painéis
[0] Encerrar               – Shutdown seguro (libera recursos IPC)
```
As permissões exibidas no canto superior direito variam conforme o papel do usuário autenticado.

---

## Arquitetura do Sistema
### Tarefas Concorrentes
O núcleo cria seis threads cooperativas, cada uma com metadados de prioridade, tipo e período:
| Tarefa | Tipo | Prioridade | Período | Responsabilidades principais |
|--------|------|------------|---------|------------------------------|
| Security Monitor | Periódica | Crítica | 1500 ms | Sensores de portas/janelas, alarmes, geração de eventos |
| Climate Control  | Periódica | Alta    | 5000 ms | Atualiza temperatura, estado HVAC e consumo climático |
| Energy Manager   | Periódica | Alta    | 3000 ms | Consolida consumo, gera diagnósticos e modo Eco |
| Light Automation | Reativa   | Normal  | —       | Responde a comandos de iluminação e automações | 
| Logger Task      | Reativa   | Alta    | —       | Persiste logs em arquivo com mutex próprio |
| Task Scheduler   | Periódica | Alta    | 1000 ms | Coordena prioridades, coleta Δt e estatísticas |

As threads periódicas chamam `msleep()` para respeitar seu período, devolvendo o controle cooperativamente. As reativas bloqueiam em semáforos aguardando mensagens.

### Comunicação e Sincronização
- **Memória compartilhada** (`SharedSystemState`) – Estrutura central acessada por todas as threads e pela UI.
- **Fila de mensagens** (`ipc.c`) – Buffer circular com mutex e semáforos (`items`/`spaces`) para comunicação assíncrona.
- **Mutexes** – Protegem escrita em log, fila de mensagens e seções críticas de estado.
- **Semáforos** – Implementam a disciplina produtor-consumidor nas filas de eventos e notificações.
- **Sinais** – `SIGINT/SIGTERM` são capturados para shutdown limpo.

### Estrutura de Arquivos
```
├── auth.c / auth.h           # Autenticação, usuários e permissões
├── config.c / config.h       # Carregamento/validação de configurações
├── ipc.c / ipc.h             # Fila de mensagens e sincronização
├── logger.c / logger.h       # Persistência de logs thread-safe
├── main.c                    # Inicialização, loop principal e teardown
├── tasks.c / tasks.h         # Threads concorrentes e scheduler cooperativo
├── ui.c / ui.h               # Interface textual e menus interativos
├── utils.c / utils.h         # Funções auxiliares (tempo, formatação, RNG)
├── config.txt                # Configuração ativa (gerada se ausente)
├── log.txt                   # Log runtime (criado automaticamente)
├── users.txt                 # Base de usuários (senha SHA256 simplificada)
└── Makefile                  # Alvos de build e utilitários
```

---

## Configuração e Logs
### Configuração (`config.txt`)
Arquivo INI simples lido na inicialização; parâmetros principais:
- `SECURITY_CHECK_INTERVAL` – intervalo do monitor de segurança (ms)
- `CLIMATE_TARGET_TEMP` – temperatura inicial desejada (°C)
- `ENERGY_SOLAR_PEAK` – geração solar máxima simulada (W)
- `LIGHT_AUTO_TIMEOUT` – tempo para apagar luzes ociosas (s)

Na ausência do arquivo, uma versão padrão é criada automaticamente e registrada no log.

### Logs (`log.txt`)
Cada linha segue o formato:
```
[2025-01-15 21:03:42] [SECURITY] Porta frontal aberta (alarme acionado)
```
Níveis disponíveis: `INFO`, `WARNING`, `ERROR`, `SECURITY`, `SYSTEM`, `AUDIT`. O arquivo cresce durante a execução e pode ser rotacionado manualmente (`make cleanlogs`).

---

## Conceitos de SO Cobertos
| Conceito | Evidência no projeto |
|----------|---------------------|
| Processos/Threads | Uso intensivo de `pthread_create`, threads periódicas e reativas |
| Programação concorrente | Subsistemas simultâneos manipulando estado compartilhado |
| Comunicação entre tarefas | Fila de mensagens com mutex + semáforos, além de memória compartilhada |
| Sincronização | Mutexes, semáforos, variáveis atômicas e controle de acesso |
| IPC / Memória compartilhada | Segmento `SharedSystemState` mapeado por `shmget`/`shmat` |
| Arquivos | Configuração (leitura), logs (escrita), base de usuários |
| Escalonamento | Scheduler cooperativo em espaço de usuário com prioridades |

---

## Comandos Úteis do Makefile
```bash
make run        # Compila e executa automaticamente
make demo       # Executa diretamente em modo demonstração (--demo)
make cleanlogs  # Mantém binário mas limpa log.txt
make dist       # Empacota o projeto em .tar.gz
```

---

## Limitações Conhecidas
- A simulação de sensores utiliza números pseudoaleatórios e não persiste histórico após reinicialização.
- Os hashes de senha são simplificados (SHA256 direto) e não incluem sal; indicados apenas para fins didáticos.
- A UI depende de terminal com suporte a Unicode/ANSI; ambientes minimalistas podem não renderizar ícones corretamente.
- O sistema roda como um único processo; apesar de demonstrar IPC e sincronização, não há múltiplos processos independentes.

---

💡 **Dica:** explore `users.txt` para criar novos perfis e testar permissões diferenciadas. Sempre finalize pelo menu `[0]` para garantir a liberação dos recursos compartilhados.

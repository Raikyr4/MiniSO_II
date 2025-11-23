# Relatório Técnico - Smart Home OS

**Disciplina**: Sistemas Operacionais II
**Projeto**: Mini Sistema Operacional em Espaço de Usuário
**Sistema Escolhido**: Automação Residencial Inteligente
**Integrantes**: Raíky, Elias e Pedro
**Data**: Janeiro de 2025

---

## 0. Conformidade com os Requisitos da Proposta

Esta seção resume como o Smart Home OS atende a cada ponto do enunciado:

- **Mini SO em espaço de usuário**: núcleo único em C sobre Linux, com threads cooperativas criadas por `pthread_create` e captura de sinais para encerramento seguro (main.c). Nenhuma modificação no escalonador do kernel é necessária.
- **Gerenciamento de tarefas**: seis tarefas concorrentes (Tabela em 3.2.2), incluindo periódicas (`Security Monitor`, `Climate Control`, `Energy Manager`, `Task Scheduler`) e reativas (`Light Automation`, `Logger Task`). Todas podem ser pausadas/retomadas pela interface.
- **Escalonamento simples**: prioridades internas (CRÍTICA, ALTA, NORMAL) e devolução cooperativa de CPU via `msleep`; reativas bloqueiam em semáforos aguardando eventos.
- **Comunicação e sincronização**: fila de mensagens com mutex + semáforos (`ipc.c`), estado global em memória compartilhada (`SharedSystemState`) e mutex dedicado ao logger para escrita em arquivo.
- **Uso de arquivos**: `config.txt` lido/gerado automaticamente (config.c) e `log.txt` produzido em tempo de execução com níveis de severidade (logger.c). Exemplos acompanham o repositório.
- **Interface de linha de comando**: menus textuais (ui.c) para visualizar estado, armar/desarmar, auditar energia, controlar iluminação e encerrar com segurança (roteiro em 6).
- **Entregáveis**: código modular, Makefile com instruções de compilação/execução, arquivos de configuração/log de exemplo e este relatório em Markdown conforme solicitado.

---

## 1. Introdução

Este relatório descreve o desenvolvimento do **Smart Home OS**, um mini sistema operacional implementado em espaço de usuário para controle e automação de ambientes residenciais inteligentes. O projeto foi desenvolvido em linguagem C sobre Linux, aplicando os principais conceitos estudados na disciplina de Sistemas Operacionais II.

O sistema gerencia de forma concorrente e coordenada múltiplos subsistemas de uma residência, incluindo segurança, climatização, energia e iluminação, demonstrando na prática conceitos fundamentais como gerenciamento de processos, comunicação inter-processos, sincronização e uso de sistema de arquivos.

---

## 2. Descrição do Sistema Escolhido

### 2.1 Motivação

Escolhemos desenvolver um sistema de automação residencial ("Smart Home") pelos seguintes motivos:

1. **Relevância Prática**: Automação residencial é um tema atual e em crescimento
2. **Complexidade Adequada**: Permite implementar todos os conceitos exigidos de forma natural
3. **Múltiplos Subsistemas**: Diversos componentes que precisam ser gerenciados concorrentemente
4. **Eventos Assíncronos**: Sensores e atuadores geram eventos que devem ser tratados de forma reativa
5. **Interface Intuitiva**: Permite criar uma experiência de usuário interessante e visual

### 2.2 Funcionalidades Implementadas

O Smart Home OS gerencia quatro subsistemas principais:

#### 2.2.1 Sistema de Segurança
- Monitoramento contínuo de sensores (portas, janelas, movimento)
- Modos de operação: DESARMADO, ARMADO, ALARME
- Detecção de intrusão e disparo de alarme
- Registro de tentativas de acesso falhadas
- Desarmamento automático do alarme após timeout configurável

#### 2.2.2 Controle de Climatização
- Monitoramento da temperatura ambiente
- Controle automático do sistema HVAC
- Ajuste de velocidade do ventilador baseado na diferença de temperatura
- Estabilização automática quando temperatura alvo é atingida
- Simulação realista de variação térmica

#### 2.2.3 Gerenciamento de Energia
- Monitoramento de consumo total em tempo real
- Simulação de geração solar (baseada no ciclo dia/noite)
- Gerenciamento de bateria com carga/descarga automática
- Alertas de consumo excessivo
- Cálculo de balanço energético (geração vs. consumo)

#### 2.2.4 Controle de Iluminação
- Controle individual de 4 cômodos (sala, cozinha, quarto, banheiro)
- Ajuste de brilho e temperatura de cor
- Automação baseada em horário (ligamento automático à noite)
- Interface para controle manual

---

## 3. Arquitetura do Mini SO

### 3.1 Visão Geral

O sistema foi projetado com uma arquitetura modular e em camadas:

```
┌─────────────────────────────────────────────────┐
│           Interface do Usuário (UI)             │
├─────────────────────────────────────────────────┤
│         Camada de Tarefas Concorrentes          │
│  [Security] [Climate] [Energy] [Light] [Logger] │
├─────────────────────────────────────────────────┤
│        Camada de Comunicação (IPC)              │
│     Message Queue + Mutex + Semaphores          │
├─────────────────────────────────────────────────┤
│          Memória Compartilhada                  │
│           (Estado do Sistema)                   │
├─────────────────────────────────────────────────┤
│         Sistema Operacional Linux               │
└─────────────────────────────────────────────────┘
```

### 3.2 Componentes Principais

#### 3.2.1 Núcleo (main.c)
- **Responsabilidade**: Inicialização, coordenação geral e shutdown
- **Funções**:
  - Criação e gerenciamento de memória compartilhada
  - Instalação de manipuladores de sinais (SIGINT, SIGTERM)
  - Loop principal do sistema
  - Cleanup seguro de recursos

#### 3.2.2 Gerenciador de Tarefas (tasks.c)
Implementa 6 tarefas concorrentes usando pthreads:

| Tarefa | Tipo | Prioridade | Período | Descrição |
|--------|------|------------|---------|-----------|
| Security Monitor | Periódica | CRÍTICA | 1500ms | Monitora sensores de segurança |
| Climate Control | Periódica | NORMAL | 5000ms | Controla temperatura |
| Energy Manager | Periódica | ALTA | 3000ms | Gerencia energia |
| Light Automation | Reativa | NORMAL | - | Controla luzes |
| Logger Task | Reativa | ALTA | - | Processa logs |
| Task Scheduler | Periódica | ALTA | 1000ms | Escalonamento |

**Características do Escalonamento**:
- Escalonamento cooperativo (tarefas devolvem controle periodicamente)
- Sistema de prioridades implementado (4 níveis)
- Tarefas periódicas usam `sleep` para intervalos regulares
- Tarefas reativas bloqueiam esperando mensagens

#### 3.2.3 Sistema de IPC (ipc.c)
Implementa comunicação entre tarefas usando:

**Fila de Mensagens**:
- Buffer circular com 100 posições
- Estrutura de mensagem com tipo, dados e timestamp
- Sincronização com mutex para acesso à fila
- Semáforos para controle de produtor-consumidor:
  - `items`: conta mensagens disponíveis para consumo
  - `spaces`: conta espaços disponíveis para produção

**Funções Principais**:
```c
void send_message(int type, const char* data);
bool receive_message(Message* msg, int timeout_ms);
```

#### 3.2.4 Sistema de Log (logger.c)
- **Sincronização**: Mutex protege escrita no arquivo
- **Níveis**: INFO, WARNING, ERROR, SECURITY, SYSTEM
- **Formato**: `[timestamp] [level] mensagem`
- **Thread-safe**: Múltiplas tarefas podem logar simultaneamente

#### 3.2.5 Interface do Usuário (ui.c)
- Menus interativos com cores ANSI
- Painéis de visualização em tempo real
- Símbolos Unicode para melhor representação visual
- Barras de progresso animadas
- Entrada de comandos do usuário

### 3.3 Memória Compartilhada

Estrutura `SharedSystemState` alocada via `shmget`/`shmat`:

```c
typedef struct {
    volatile bool system_running;
    SecurityState security;
    ClimateState climate;
    EnergyState energy;
    LightState lights[MAX_ROOMS];
    unsigned long uptime_seconds;
    int total_events;
} SharedSystemState;
```

**Benefícios**:
- Estado global acessível por todas as tarefas
- Persistência independente de threads individuais
- Eficiência (sem cópias de dados)

---

## 4. Comunicação e Sincronização

### 4.1 Mecanismos Utilizados

#### 4.1.1 Mutex (pthread_mutex_t)
**Uso**: Proteção de seções críticas

**Locais de Aplicação**:
1. **Fila de mensagens**: Protege manipulação de head, tail e count
2. **Logger**: Garante escrita atômica no arquivo de log
3. **Recursos compartilhados**: Acesso a variáveis globais

**Exemplo de Uso**:
```c
pthread_mutex_lock(&g_message_queue.mutex);
// Seção crítica: manipula fila
g_message_queue.tail = (g_message_queue.tail + 1) % 100;
pthread_mutex_unlock(&g_message_queue.mutex);
```

#### 4.1.2 Semáforos (sem_t)
**Uso**: Sincronização produtor-consumidor

**Implementação na Fila**:
- `items`: Inicializado em 0, incrementado ao adicionar mensagem
- `spaces`: Inicializado em 100, decrementado ao adicionar mensagem

**Fluxo de Envio**:
1. Aguarda espaço disponível (`sem_wait(&spaces)`)
2. Lock do mutex
3. Adiciona mensagem
4. Unlock do mutex
5. Sinaliza item disponível (`sem_post(&items)`)

**Fluxo de Recebimento**:
1. Aguarda mensagem disponível (`sem_wait(&items)`)
2. Lock do mutex
3. Remove mensagem
4. Unlock do mutex
5. Sinaliza espaço disponível (`sem_post(&spaces)`)

#### 4.1.3 Memória Compartilhada
**Uso**: Compartilhamento de estado entre tarefas

**Vantagens**:
- Acesso rápido (memória local)
- Não requer cópia de dados
- Persistência durante vida do sistema

**Desafios**:
- Requer sincronização cuidadosa
- Variáveis devem ser `volatile` quando apropriado

### 4.2 Prevenção de Condições de Corrida

**Problemas Identificados e Soluções**:

1. **Acesso simultâneo à fila de mensagens**
   - Solução: Mutex protege todas as operações

2. **Escrita concorrente no arquivo de log**
   - Solução: Mutex específico para operações de I/O

3. **Leitura/escrita do estado compartilhado**
   - Solução: Acesso atômico usando `volatile` e operações curtas

4. **Shutdown concorrente**
   - Solução: Flag `system_running` em memória compartilhada, verificada por todas as tarefas

---

## 5. Sistema de Arquivos

### 5.1 Arquivo de Configuração (config.txt)

**Formato**: Pares chave=valor com comentários
```ini
SENSOR_CHECK_INTERVAL=2000
TARGET_TEMPERATURE=22.0
```

**Implementação**:
- Parsing linha por linha
- Ignorar comentários (#)
- Validação de valores
- Criação automática com valores padrão se não existir

**Parâmetros Configuráveis**:
- Intervalos de verificação de sensores
- Timeouts de automação
- Limites de temperatura e energia

### 5.2 Arquivo de Log (log.txt)

**Características**:
- Append-only (preserva histórico)
- Formato estruturado com timestamp
- Separação por níveis de severidade
- Cabeçalho/rodapé de sessão

**Eventos Registrados**:
- Inicialização/shutdown do sistema
- Mudanças de estado dos subsistemas
- Alarmes e alertas de segurança
- Erros e avisos
- Ativações de dispositivos

---

## 6. Fluxo de Validação Sugerido

O roteiro abaixo pode ser executado manualmente ou observado pela demonstração automática integrada (`./smarthome_os --demo`). Ele garante que todos os requisitos do trabalho sejam verificados na prática.

1. **Compilação e inicialização**  
   Execute `make` para compilar o projeto e, em seguida, `./smarthome_os`. Autentique-se com `admin/admin123`. O processo de login limita tentativas, registra auditoria e habilita permissões administrativas.

2. **Status geral `[1]`**  
   Verifique o uptime, o consumo consolidado e a tabela de tarefas com descrições amigáveis e o tempo desde a última execução (Δt). Retorne a esse painel após outras interações para observar a evolução das métricas.

3. **Painel de segurança `[2]`**  
   Arme o sistema, abra a porta frontal para acionar o alarme e gere ao menos uma tentativa inválida de acesso. Em seguida, normalize o perímetro para validar o fluxo completo e o impacto no consumo da categoria “Segurança”.

4. **Climatização `[3]`**  
   Ajuste a temperatura alvo, ligue o HVAC e experimente os modos Eco e Turbo. Observe os valores de ventilação e a atualização do consumo climático estimado pela tarefa periódica.

5. **Energia `[4]`**  
   Ative o modo economia, execute a auditoria para identificar o subsistema de maior consumo, conecte e desconecte a carga pesada e alterne o status de conexão à rede para testar bateria, alertas e registros em log.

6. **Iluminação `[5]`**  
   Ligue e apague diferentes cômodos, ajustando seus níveis de brilho. Confirme a repercussão dessas ações no painel de energia e nos totais de consumo.

7. **Logs `[6]`**  
   Visualize as 20 entradas mais recentes para comprovar o registro das interações anteriores e dos eventos automatizados.

8. **Gerenciamento de tarefas `[7]`**  
   Pause e retome ao menos uma tarefa periódica (por exemplo, Climate Control). O estado exibido deve mudar para “PAUSADA” e o Δt permanecer congelado até a retomada.

9. **Trocar usuário `[8]`**  
   Faça login com um perfil convidado para verificar menus em modo leitura e, por fim, retorne ao administrador para encerrar o sistema com segurança (`[0]`).

Esse fluxo cobre autenticação, tarefas periódicas e reativas, comunicação assíncrona, sincronização, uso de arquivos e a interação integral da interface textual.

---

## 7. Principais Decisões de Projeto

### 7.1 Escolha de Pthreads

**Decisão**: Usar threads (pthread) ao invés de processos (fork)

**Justificativa**:
- Compartilhamento natural de memória
- Menor overhead de criação
- Comunicação mais eficiente
- Mais apropriado para tarefas cooperativas

### 7.2 Escalonamento Cooperativo

**Decisão**: Escalonamento cooperativo com `sleep`/`msleep`

**Justificativa**:
- Simplicidade de implementação
- Previsibilidade de comportamento
- Não requer alteração do escalonador do Linux
- Adequado para tarefas periódicas

**Trade-off Aceito**: Tarefas devem cooperar (não há preempção)

### 7.3 Interface Colorida

**Decisão**: Usar cores ANSI e símbolos Unicode

**Justificativa**:
- Melhora experiência do usuário
- Facilita identificação visual de informações
- Diferencia estados críticos de normais
- Demonstra que SO pode ter interface agradável

**Consideração**: Requer terminal compatível (padrão em Linux moderno)

### 7.4 Simulação de Sensores

**Decisão**: Gerar valores aleatórios para simular sensores

**Justificativa**:
- Permite teste sem hardware real
- Demonstra variabilidade realista
- Facilita teste de casos extremos
- Mantém sistema dinâmico e interessante

### 7.5 Estrutura Modular

**Decisão**: Separar código em módulos independentes (5 arquivos .c)

**Justificativa**:
- Facilita manutenção
- Permite desenvolvimento paralelo
- Melhora legibilidade
- Segue boas práticas de engenharia de software

---

## 8. Dificuldades Encontradas

### 8.1 Sincronização de Shutdown

**Problema**: Garantir que todas as tarefas finalizem corretamente

**Solução Implementada**:
1. Flag `system_running` em memória compartilhada
2. Verificação periódica da flag em todas as tarefas
3. `pthread_join` para aguardar término
4. Cleanup ordenado de recursos

### 8.2 Deadlock na Fila de Mensagens

**Problema Inicial**: Possibilidade de deadlock se produtor e consumidor esperassem indefinidamente

**Solução**:
- Uso de `sem_timedwait` com timeout
- Tratamento de caso de timeout
- Logs de erro quando fila cheia/vazia por muito tempo

### 8.3 Condições de Corrida no Estado Compartilhado

**Problema**: Múltiplas tarefas acessando/modificando estado simultaneamente

**Solução**:
- Uso criterioso de `volatile` para variáveis críticas
- Operações de leitura/escrita mantidas atômicas e curtas
- Documentação clara sobre quais tarefas modificam quais campos

### 8.4 Gerenciamento de Memória Compartilhada

**Problema**: Segmentos órfãos após crashes durante desenvolvimento

**Solução**:
- Cleanup adequado em `atexit` e handlers de sinal
- Comando `ipcrm` para limpeza manual
- Key única e bem definida (1234)

### 8.5 Formatação da Interface no Terminal

**Problema**: Diferentes terminais renderizam ANSI codes de forma diferente

**Solução**:
- Teste em múltiplos terminais (GNOME Terminal, xterm, Konsole)
- Uso de sequências ANSI padrão e amplamente suportadas
- Fallback para mensagens simples se cores não funcionarem

---

## 9. Possíveis Melhorias

### 9.1 Curto Prazo

1. **Menu de Configurações Interativo**
   - Permitir modificar parâmetros sem editar arquivo
   - Aplicar mudanças em tempo real

2. **Controle Manual de Dispositivos**
   - Interface para ligar/desligar luzes manualmente
   - Ajuste de temperatura alvo via menu
   - Armar/desarmar sistema de segurança

3. **Gráficos de Histórico**
   - Plotar consumo de energia ao longo do tempo
   - Histórico de temperatura
   - Timeline de eventos de segurança

### 9.2 Médio Prazo

1. **Comunicação Real via Serial/GPIO**
   - Integrar com hardware real (Arduino, Raspberry Pi)
   - Leitura de sensores físicos
   - Controle de atuadores reais

2. **Interface Web**
   - Servidor HTTP embarcado
   - Dashboard acessível via navegador
   - API REST para controle remoto

3. **Aprendizado de Máquina**
   - Detectar padrões de uso
   - Otimizar automações
   - Previsão de consumo

### 9.3 Longo Prazo

1. **Suporte Multi-Casa**
   - Gerenciar múltiplas residências
   - Isolamento de estados
   - Controle centralizado

2. **Integração com Assistentes Virtuais**
   - Comandos por voz
   - Integração com Alexa/Google Home
   - Automações por agenda

3. **Modo Simulação Avançado**
   - Física térmica mais realista
   - Modelo de propagação de luz
   - Simulação de consumo detalhada

---

## 10. Conclusão

O desenvolvimento do Smart Home OS foi extremamente enriquecedor, permitindo aplicar na prática todos os conceitos fundamentais de Sistemas Operacionais:

**Conceitos Aplicados**:
✅ Processos e threads com múltiplas tarefas concorrentes  
✅ Escalonamento cooperativo com prioridades  
✅ Comunicação inter-processos via fila de mensagens  
✅ Sincronização com mutex e semáforos  
✅ Uso de memória compartilhada  
✅ Sistema de arquivos para configuração e log  
✅ Interface com usuário interativa  

O sistema demonstra que conceitos teóricos de SO podem ser aplicados em cenários práticos e interessantes. A escolha de um tema de automação residencial tornou o projeto mais motivador e permitiu explorar aspectos de tempo real, eventos assíncronos e múltiplos subsistemas concorrentes.

Apesar dos desafios encontrados durante o desenvolvimento, especialmente relacionados a sincronização e gerenciamento de recursos compartilhados, o resultado final é um sistema robusto, funcional e visualmente agradável que cumpre todos os requisitos do trabalho.

O Smart Home OS serve como uma base sólida que pode ser expandida no futuro com novas funcionalidades, integração com hardware real e técnicas mais avançadas de controle e automação.

---

## 11. Referências

1. **The Linux Programming Interface** - Michael Kerrisk
2. **POSIX Threads Programming** - LLNL Tutorial
3. **System V IPC** - Linux Manual Pages
4. **Modern Operating Systems** - Andrew Tanenbaum
5. **Operating System Concepts** - Silberschatz, Galvin, Gagne
6. **pthread(7)** - Linux Programmer's Manual
7. **sem_overview(7)** - Linux Programmer's Manual
8. **shmget(2), shmat(2)** - Linux System Calls
9. **ANSI Escape Sequences** - Wikipedia
10. Documentação do GCC e GNU Make

---

**Fim do Relatório**

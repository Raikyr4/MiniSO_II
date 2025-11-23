#include "smarthome_os.h"

// ==================== VARIÁVEIS GLOBAIS ====================

SystemConfig g_config;
SharedSystemState* g_shared_state = NULL;
int g_shm_id = -1;
pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
MessageQueue g_message_queue;
Task g_tasks[MAX_TASKS];
int g_task_count = 0;
volatile sig_atomic_t g_shutdown_requested = 0;

// ==================== FUNÇÕES AUXILIARES ====================

void signal_handler(int signum) {
    if (signum == SIGINT || signum == SIGTERM) {
        g_shutdown_requested = 1;
        if (g_shared_state) {
            g_shared_state->system_running = false;
        }
        log_message(LOG_SYSTEM, "Sinal de shutdown recebido");
    }
}

void init_shared_memory(void) {
    // Cria segmento de memória compartilhada
    g_shm_id = shmget(SHM_KEY, sizeof(SharedSystemState), IPC_CREAT | 0666);
    if (g_shm_id < 0) {
        perror("Erro ao criar memória compartilhada");
        exit(1);
    }
    
    // Anexa o segmento de memória
    g_shared_state = (SharedSystemState*)shmat(g_shm_id, NULL, 0);
    if (g_shared_state == (void*)-1) {
        perror("Erro ao anexar memória compartilhada");
        exit(1);
    }
    
    // Inicializa o estado compartilhado
    memset(g_shared_state, 0, sizeof(SharedSystemState));
    g_shared_state->system_running = true;
    g_shared_state->emergency_shutdown = false;
    g_shared_state->start_time = time(NULL);
    
    // Inicializa segurança
    g_shared_state->security.mode = SECURITY_DISARMED;
    g_shared_state->security.alarm_active = false;
    g_shared_state->security.motion_detected = false;
    g_shared_state->security.failed_access_attempts = 0;
    
    // Inicializa clima
    g_shared_state->climate.current_temperature = 22.0f;
    g_shared_state->climate.target_temperature = g_config.target_temperature;
    g_shared_state->climate.hvac_active = false;
    g_shared_state->climate.fan_speed = 1;
    g_shared_state->climate.manual_override = false;
    g_shared_state->climate.manual_override_until = 0;

    // Inicializa energia
    g_shared_state->energy.total_consumption = 500;
    g_shared_state->energy.solar_generation = 0;
    g_shared_state->energy.grid_connected = true;
    g_shared_state->energy.battery_level = 75;
    g_shared_state->energy.lighting_consumption = 0;
    g_shared_state->energy.climate_consumption = 0;
    g_shared_state->energy.security_consumption = 0;
    g_shared_state->energy.auxiliary_consumption = 0;
    g_shared_state->energy.base_load = 120;
    g_shared_state->energy.energy_saving_mode = false;
    g_shared_state->energy.manual_load = 0;

    // Inicializa luzes (todas apagadas)
    for (int i = 0; i < MAX_ROOMS; i++) {
        g_shared_state->lights[i].is_on = false;
        g_shared_state->lights[i].brightness = 100;
        g_shared_state->lights[i].color_temp = 4000;
    }
    
    log_message(LOG_SYSTEM, "Memória compartilhada inicializada");
}

void cleanup_shared_memory(void) {
    if (g_shared_state != NULL && g_shared_state != (void*)-1) {
        shmdt(g_shared_state);
    }

    if (g_shm_id >= 0) {
        shmctl(g_shm_id, IPC_RMID, NULL);
        g_shm_id = -1;
    }

    g_shared_state = NULL;

    log_message(LOG_SYSTEM, "Memória compartilhada liberada");
}

void init_system(void) {
    printf("\n");
    print_colored(COLOR_CYAN, "╔════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                                                        ║\n");
    print_colored(COLOR_CYAN, "║          ");
    print_colored(COLOR_YELLOW, "SMART HOME OS v1.0");
    print_colored(COLOR_CYAN, "                            ║\n");
    print_colored(COLOR_CYAN, "║     ");
    print_colored(COLOR_WHITE, "Sistema Operacional de Automação Residencial");
    print_colored(COLOR_CYAN, "       ║\n");
    print_colored(COLOR_CYAN, "║                                                        ║\n");
    print_colored(COLOR_CYAN, "╚════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    print_colored(COLOR_BLUE, "[INIT] Inicializando sistema...\n\n");
    
    // Instala manipuladores de sinais
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    print_colored(COLOR_GREEN, "  %s Manipuladores de sinal instalados\n", SYMBOL_CHECK);
    usleep(200000);
    
    // Carrega configuração
    if (!load_config(CONFIG_FILE)) {
        print_colored(COLOR_YELLOW, "  %s Criando configuração padrão\n", SYMBOL_WARN);
        create_default_config();
        load_config(CONFIG_FILE);
    } else {
        print_colored(COLOR_GREEN, "  %s Configuração carregada\n", SYMBOL_CHECK);
    }
    usleep(200000);
    
    // Inicializa logger
    init_logger();
    print_colored(COLOR_GREEN, "  %s Sistema de log inicializado\n", SYMBOL_CHECK);
    usleep(200000);
    
    // Inicializa memória compartilhada
    init_shared_memory();
    print_colored(COLOR_GREEN, "  %s Memória compartilhada criada\n", SYMBOL_CHECK);
    usleep(200000);
    
    // Inicializa IPC
    init_ipc();
    print_colored(COLOR_GREEN, "  %s Sistema de IPC inicializado\n", SYMBOL_CHECK);
    usleep(200000);

    // Inicializa sistema de autenticação
    init_auth_system();
    print_colored(COLOR_GREEN, "  %s Usuários carregados\n", SYMBOL_CHECK);
    usleep(200000);

    // Inicializa tarefas
    init_tasks();
    print_colored(COLOR_GREEN, "  %s Tarefas do sistema criadas\n", SYMBOL_CHECK);
    usleep(200000);
    
    // Inicializa UI
    init_ui();
    print_colored(COLOR_GREEN, "  %s Interface de usuário pronta\n", SYMBOL_CHECK);
    usleep(200000);
    
    printf("\n");
    print_colored(COLOR_GREEN, "[READY] Sistema operacional inicializado com sucesso!\n");
    usleep(1000000);
    
    log_message(LOG_SYSTEM, "Smart Home OS iniciado");
}

void cleanup_system(void) {
    printf("\n");
    print_colored(COLOR_YELLOW, "[SHUTDOWN] Encerrando sistema...\n\n");
    
    // Sinaliza todas as tarefas para pararem
    if (g_shared_state) {
        g_shared_state->system_running = false;
    }
    
    // Aguarda um pouco para as tarefas finalizarem
    sleep(1);
    
    // Limpa tarefas
    cleanup_tasks();
    print_colored(COLOR_GREEN, "  %s Tarefas finalizadas\n", SYMBOL_CHECK);
    
    // Limpa IPC
    cleanup_ipc();
    print_colored(COLOR_GREEN, "  %s IPC liberado\n", SYMBOL_CHECK);
    
    // Limpa memória compartilhada
    cleanup_shared_memory();
    print_colored(COLOR_GREEN, "  %s Memória compartilhada liberada\n", SYMBOL_CHECK);
    
    // Limpa logger
    log_message(LOG_SYSTEM, "Smart Home OS encerrado");
    cleanup_logger();
    print_colored(COLOR_GREEN, "  %s Logger finalizado\n", SYMBOL_CHECK);
    
    printf("\n");
    print_colored(COLOR_CYAN, "Sistema encerrado com segurança. Até logo!\n\n");
}

void update_uptime(void) {
    if (g_shared_state) {
        g_shared_state->uptime_seconds = (unsigned long)difftime(time(NULL), 
                                                                 g_shared_state->start_time);
    }
}

// ==================== FUNÇÃO PRINCIPAL ====================

int main(int argc, char* argv[]) {
    (void)argc; // Parâmetro não usado
    (void)argv; // Parâmetro não usado
    
    printf("\033[2J\033[H"); // Limpa tela
    
    // Inicializa o sistema
    init_system();

    if (!prompt_user_login()) {
        cleanup_system();
        return 1;
    }

    // Loop principal do sistema
    while (!g_shutdown_requested && g_shared_state && g_shared_state->system_running) {
        // Atualiza uptime
        update_uptime();
        
        // Verifica se há emergência
        if (g_shared_state->emergency_shutdown) {
            log_message(LOG_ERROR, "EMERGÊNCIA: Shutdown de emergência ativado!");
            break;
        }
        
        // Exibe interface do usuário
        display_main_menu();
        handle_user_input();
        
        // Pequeno delay para não sobrecarregar a CPU
        usleep(100000);
    }
    
    // Limpeza e encerramento
    cleanup_system();
    
    return 0;
}

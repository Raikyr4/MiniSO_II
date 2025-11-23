#include "smarthome_os.h"
#include <stdarg.h>
#include <ctype.h>

// Declarações antecipadas de auxiliares definidos mais adiante
static void set_climate_override(int seconds);
static void trigger_security_alarm(const char* message);
void print_separator(void);

// ==================== FUNÇÕES AUXILIARES DE UI ====================

static void strip_newline(char* str) {
    if (!str) return;
    str[strcspn(str, "\n")] = '\0';
}

static void wait_for_enter(void) {
    print_colored(COLOR_GRAY, "\n  Pressione ENTER para continuar...");
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        // descarta caracteres remanescentes
    }
}

static void demo_pause(int milliseconds) {
    if (milliseconds <= 0) {
        milliseconds = 500;
    }
    fflush(stdout);
    msleep(milliseconds);
}

static int prompt_room_selection(void) {
    print_colored(COLOR_WHITE, "\n  Selecione o cômodo:\n");
    for (int i = 0; i < MAX_ROOMS; i++) {
        print_colored(COLOR_CYAN, "    [%d] %s\n", i + 1, get_room_name(i));
    }
    print_colored(COLOR_WHITE, "    [0] Cancelar\n\n  Opção: ");

    char input[16];
    if (!fgets(input, sizeof(input), stdin)) {
        return -1;
    }

    strip_newline(input);
    int choice = atoi(input);
    if (choice <= 0 || choice > MAX_ROOMS) {
        return -1;
    }
    return choice - 1;
}

static int prompt_brightness(void) {
    print_colored(COLOR_WHITE, "\n  Informe o brilho (0 a 100): ");
    char input[16];
    if (!fgets(input, sizeof(input), stdin)) {
        return -1;
    }
    strip_newline(input);
    return clamp(atoi(input), 0, 100);
}

static void increment_event_counter(void) {
    if (g_shared_state) {
        g_shared_state->total_events++;
    }
}

static void describe_task_status(const Task* task,
                                 char* buffer,
                                 size_t buffer_size,
                                 const char** symbol,
                                 const char** color) {
    if (!task || !buffer || !symbol || !color || buffer_size == 0) {
        return;
    }

    time_t now = time(NULL);
    double seconds_since_exec = difftime(now, task->last_execution);

    if (!task->enabled) {
        strncpy(buffer, "PAUSADA", buffer_size);
        *symbol = "■";
        *color = COLOR_RED;
        return;
    }

    switch (task->state) {
        case TASK_STATE_RUNNING:
            strncpy(buffer, "EXECUTANDO", buffer_size);
            *symbol = "▶";
            *color = COLOR_GREEN;
            break;
        case TASK_STATE_IDLE:
            strncpy(buffer, "AGUARDANDO", buffer_size);
            *symbol = "⏹";
            *color = COLOR_GRAY;
            break;
        case TASK_STATE_BLOCKED:
            if (task->is_periodic) {
                double expected = (task->period_ms > 0) ?
                    ((double)task->period_ms / 1000.0) : 1.0;
                if (seconds_since_exec <= expected + 0.5) {
                    strncpy(buffer, "CICLO AGENDADO", buffer_size);
                    *symbol = "⏳";
                    *color = COLOR_YELLOW;
                } else {
                    strncpy(buffer, "AGUARDANDO LIBERAÇÃO", buffer_size);
                    *symbol = "…";
                    *color = COLOR_YELLOW;
                }
            } else {
                strncpy(buffer, "AGUARDANDO EVENTOS", buffer_size);
                *symbol = "⌛";
                *color = COLOR_CYAN;
            }
            break;
        case TASK_STATE_TERMINATED:
        default:
            strncpy(buffer, "ENCERRADA", buffer_size);
            *symbol = "■";
            *color = COLOR_RED;
            break;
    }

    buffer[buffer_size - 1] = '\0';
}

static void render_task_overview(void) {
    time_t now = time(NULL);
    for (int i = 0; i < g_task_count; i++) {
        char status_text[32];
        const char* status_symbol = "■";
        const char* status_color = COLOR_GRAY;
        describe_task_status(&g_tasks[i], status_text, sizeof(status_text),
                             &status_symbol, &status_color);

        print_colored(COLOR_WHITE, "  [%d] %s ", i + 1, status_symbol);
        print_colored(COLOR_CYAN, "%-20s", g_tasks[i].name);
        print_colored(status_color, " %s", status_text);

        if (g_tasks[i].enabled) {
            double delta = difftime(now, g_tasks[i].last_execution);
            print_colored(COLOR_GRAY, "  (Δt=%.1fs)", delta);
        }

        printf("\n");
    }
}

static void demo_stage_header(const char* title, const char* description) {
    clear_screen();
    display_banner();
    display_user_info();

    print_colored(COLOR_MAGENTA, "\n  ▶ %s\n", title);
    if (description && description[0] != '\0') {
        print_colored(COLOR_WHITE, "  %s\n", description);
    }
    print_separator();
}

static void demo_mark_event(void) {
    increment_event_counter();
    demo_pause(250);
}

static void demo_wait_for_updates(void) {
    demo_pause(3200);
}

void run_automated_demo(void) {
    if (!g_shared_state) {
        print_colored(COLOR_RED, "\n  Estado compartilhado indisponível para demonstração.\n");
        wait_for_enter();
        return;
    }

    if (!user_has_min_role(USER_ROLE_OPERATOR)) {
        print_colored(COLOR_RED, "\n  Apenas operadores ou administradores podem executar a demonstração guiada.\n");
        wait_for_enter();
        return;
    }

    SecurityState backup_security = g_shared_state->security;
    ClimateState backup_climate = g_shared_state->climate;
    EnergyState backup_energy = g_shared_state->energy;
    LightState backup_lights[MAX_ROOMS];
    memcpy(backup_lights, g_shared_state->lights, sizeof(backup_lights));

    const char* username = (g_current_user) ? g_current_user->username : "desconhecido";
    log_message(LOG_SYSTEM, "Demonstração automatizada iniciada por %s", username);
    demo_mark_event();

    // Etapa 1: visão geral do status
    demo_stage_header("1. Status Geral", "Coletando panorama do sistema antes das ações automatizadas.");
    display_system_status();
    demo_wait_for_updates();

    // Etapa 2: Segurança
    demo_stage_header("2. Painel de Segurança", "Arma o perímetro, abre a porta frontal e força um disparo de alarme.");
    g_shared_state->security.mode = SECURITY_ARMED;
    g_shared_state->security.motion_detected = true;
    log_message(LOG_SECURITY, "Demonstração: sistema armado automaticamente");
    demo_mark_event();

    g_shared_state->security.front_door.is_open = true;
    g_shared_state->security.front_door.last_change = time(NULL);
    log_message(LOG_SECURITY, "Demonstração: porta frontal aberta para inspeção guiada");
    demo_mark_event();

    trigger_security_alarm("Demonstração: violação simulada durante tour automatizado");
    demo_wait_for_updates();
    display_security_panel();
    demo_wait_for_updates();

    // Etapa 3: Climatização
    demo_stage_header("3. Controle de Climatização", "Ativa o HVAC em modo manual com alvo agressivo e ventoinha máxima.");
    g_shared_state->climate.target_temperature = backup_climate.current_temperature - 3.0f;
    g_shared_state->climate.hvac_active = true;
    g_shared_state->climate.fan_speed = 3;
    set_climate_override(900);
    log_message(LOG_SYSTEM, "Demonstração: HVAC ativado em override manual");
    demo_mark_event();
    demo_wait_for_updates();
    display_climate_panel();
    demo_wait_for_updates();

    // Etapa 4: Energia
    demo_stage_header("4. Gerenciamento de Energia", "Aciona modo economia, desconecta da rede e adiciona carga auxiliar pesada.");
    g_shared_state->energy.energy_saving_mode = true;
    g_shared_state->energy.grid_connected = false;
    g_shared_state->energy.manual_load = 320;
    log_message(LOG_SYSTEM, "Demonstração: auditoria energética com rede desconectada");
    demo_mark_event();
    demo_wait_for_updates();
    display_energy_panel();
    demo_wait_for_updates();

    // Etapa 5: Iluminação
    demo_stage_header("5. Controle de Iluminação", "Liga ambientes principais e ajusta níveis de brilho distintos.");
    for (int i = 0; i < MAX_ROOMS; i++) {
        g_shared_state->lights[i].is_on = true;
        g_shared_state->lights[i].brightness = 40 + (i * 20);
        if (g_shared_state->lights[i].brightness > 100) {
            g_shared_state->lights[i].brightness = 100;
        }
    }
    log_message(LOG_SYSTEM, "Demonstração: cenas de iluminação configuradas automaticamente");
    demo_mark_event();
    demo_wait_for_updates();
    display_lights_panel();
    demo_wait_for_updates();

    // Etapa 6: Logs
    demo_stage_header("6. Registro de Eventos", "Apresenta as entradas mais recentes para auditoria.");
    display_recent_logs(12);
    demo_wait_for_updates();

    // Etapa 7: Tarefas
    demo_stage_header("7. Monitoramento de Tarefas", "Mostra o estado atual das threads cooperativas em execução.");
    render_task_overview();
    demo_wait_for_updates();

    // Etapa 8: Consolidação e restauração
    demo_stage_header("8. Estado Consolidado", "Resumo após as ações para validar consumo e contadores.");
    display_system_status();
    print_colored(COLOR_YELLOW, "\n  Restaurando configurações originais do sistema...\n");
    demo_pause(800);

    g_shared_state->security = backup_security;
    g_shared_state->climate = backup_climate;
    g_shared_state->energy = backup_energy;
    memcpy(g_shared_state->lights, backup_lights, sizeof(backup_lights));

    log_message(LOG_SYSTEM, "Demonstração automatizada concluída por %s", username);
    demo_mark_event();

    print_colored(COLOR_GREEN, "\n  %s Demonstração concluída. Estado original restaurado.\n", SYMBOL_CHECK);
    wait_for_enter();
}

static void set_climate_override(int seconds) {
    if (!g_shared_state) return;
    g_shared_state->climate.manual_override = true;
    g_shared_state->climate.manual_override_until = time(NULL) + seconds;
}

static int estimate_light_draw(int brightness) {
    if (!g_shared_state) return 0;
    int factor = g_shared_state->energy.energy_saving_mode ? 4 : 6;
    brightness = clamp(brightness, 0, 100);
    return 10 + (brightness * factor) / 10;
}

static const char* describe_top_energy_consumer(int* out_value) {
    if (!g_shared_state) {
        if (out_value) *out_value = 0;
        return "indisponível";
    }

    int segments[5] = {
        g_shared_state->energy.base_load,
        g_shared_state->energy.lighting_consumption,
        g_shared_state->energy.climate_consumption,
        g_shared_state->energy.security_consumption,
        g_shared_state->energy.auxiliary_consumption
    };

    const char* labels[5] = {
        "Carga essencial",
        "Iluminação",
        "Climatização",
        "Segurança",
        "Dispositivos extras"
    };

    int index = 0;
    for (int i = 1; i < 5; i++) {
        if (segments[i] > segments[index]) {
            index = i;
        }
    }

    if (out_value) {
        *out_value = segments[index];
    }
    return labels[index];
}

static void trigger_security_alarm(const char* message) {
    if (!g_shared_state) return;
    g_shared_state->security.alarm_active = true;
    g_shared_state->security.mode = SECURITY_ALARM;
    if (message) {
        send_message(3, message);
        log_message(LOG_SECURITY, "%s", message);
    }
    increment_event_counter();
}

void print_colored(const char* color, const char* format, ...) {
    va_list args;
    va_start(args, format);
    printf("%s", color);
    vprintf(format, args);
    printf("%s", COLOR_RESET);
    va_end(args);
}

void clear_screen(void) {
    printf("\033[2J\033[H");
}

void print_separator(void) {
    print_colored(COLOR_GRAY, "────────────────────────────────────────────────────────────────────────────────\n");
}

void print_box(const char* title, int width) {
    print_colored(COLOR_CYAN, "╔");
    for (int i = 0; i < width - 2; i++) printf("═");
    printf("╗\n");
    
    size_t title_len = strlen(title);
    int padding = (width - (int)title_len - 2) / 2;
    print_colored(COLOR_CYAN, "║");
    for (int i = 0; i < padding; i++) printf(" ");
    print_colored(COLOR_WHITE, "%s", title);
    for (int i = 0; i < width - (int)title_len - padding - 2; i++) printf(" ");
    print_colored(COLOR_CYAN, "║\n");
    
    print_colored(COLOR_CYAN, "╚");
    for (int i = 0; i < width - 2; i++) printf("═");
    printf("╝\n");
}

void display_loading_bar(int percentage) {
    int bar_width = 40;
    int filled = (percentage * bar_width) / 100;
    
    printf("[");
    for (int i = 0; i < filled; i++) {
        print_colored(COLOR_GREEN, "█");
    }
    for (int i = filled; i < bar_width; i++) {
        print_colored(COLOR_GRAY, "░");
    }
    printf("] %3d%%", percentage);
}

void init_ui(void) {
    // Inicialização da interface (se necessário)
}

bool prompt_user_login(void) {
    const int max_attempts = 3;
    char username[64];
    char password[64];

    for (int attempt = 1; attempt <= max_attempts; attempt++) {
        clear_screen();
        display_banner();

        print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                           AUTENTICAÇÃO DO SISTEMA                        ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        print_colored(COLOR_WHITE, "  Tentativa %d de %d\n\n", attempt, max_attempts);

        print_colored(COLOR_WHITE, "  Usuário: ");
        if (!fgets(username, sizeof(username), stdin)) {
            return false;
        }
        strip_newline(username);

        print_colored(COLOR_WHITE, "  Senha:   ");
        if (!fgets(password, sizeof(password), stdin)) {
            return false;
        }
        strip_newline(password);

        UserAccount* user = NULL;
        if (verify_credentials(username, password, &user)) {
            set_current_user(user);
            if (g_shared_state) {
                g_shared_state->total_events++;
            }

            print_colored(COLOR_GREEN, "\n  %s Autenticação realizada com sucesso!\n", SYMBOL_CHECK);
            usleep(800000);
            return true;
        }

        log_message(LOG_SECURITY, "Falha de login para usuário '%s'", username);
        print_colored(COLOR_RED, "\n  %s Credenciais inválidas.\n", SYMBOL_CROSS);
        usleep(800000);
    }

    print_colored(COLOR_RED, "\n  %s Número máximo de tentativas excedido.\n", SYMBOL_WARN);
    return false;
}

void display_banner(void) {
    clear_screen();
    printf("\n");
    print_colored(COLOR_CYAN, "  ███████╗███╗   ███╗ █████╗ ██████╗ ████████╗    ██╗  ██╗ ██████╗ ███╗   ███╗███████╗\n");
    print_colored(COLOR_CYAN, "  ██╔════╝████╗ ████║██╔══██╗██╔══██╗╚══██╔══╝    ██║  ██║██╔═══██╗████╗ ████║██╔════╝\n");
    print_colored(COLOR_BLUE, "  ███████╗██╔████╔██║███████║██████╔╝   ██║       ███████║██║   ██║██╔████╔██║█████╗  \n");
    print_colored(COLOR_BLUE, "  ╚════██║██║╚██╔╝██║██╔══██║██╔══██╗   ██║       ██╔══██║██║   ██║██║╚██╔╝██║██╔══╝  \n");
    print_colored(COLOR_MAGENTA, "  ███████║██║ ╚═╝ ██║██║  ██║██║  ██║   ██║       ██║  ██║╚██████╔╝██║ ╚═╝ ██║███████╗\n");
    print_colored(COLOR_MAGENTA, "  ╚══════╝╚═╝     ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝       ╚═╝  ╚═╝ ╚═════╝ ╚═╝     ╚═╝╚══════╝\n");
    print_colored(COLOR_CYAN, "                              Operating System v1.0                               \n");
    printf("\n");
}

const char* get_room_name(RoomType room) {
    switch (room) {
        case ROOM_LIVING:   return "Sala de Estar";
        case ROOM_KITCHEN:  return "Cozinha     ";
        case ROOM_BEDROOM:  return "Quarto      ";
        case ROOM_BATHROOM: return "Banheiro    ";
        default:            return "Desconhecido";
    }
}

void display_user_info(void) {
    print_colored(COLOR_WHITE, "  Usuário autenticado: ");
    if (g_current_user) {
        print_colored(COLOR_GREEN, "%s", g_current_user->username);
        print_colored(COLOR_CYAN, " (%s)\n\n", get_role_name(g_current_user->role));
    } else {
        print_colored(COLOR_YELLOW, "nenhum\n\n");
    }
}

void display_system_status(void) {
    if (!g_shared_state) return;
    
    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                           STATUS DO SISTEMA                              ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    // Uptime
    unsigned long uptime = g_shared_state->uptime_seconds;
    int hours = uptime / 3600;
    int minutes = (uptime % 3600) / 60;
    int seconds = uptime % 60;
    
    print_colored(COLOR_WHITE, "  ⏱  Tempo de Operação: ");
    print_colored(COLOR_GREEN, "%02d:%02d:%02d\n", hours, minutes, seconds);
    
    print_colored(COLOR_WHITE, "  📊 Total de Eventos:   ");
    print_colored(COLOR_GREEN, "%d\n\n", g_shared_state->total_events);

    // Segurança
    print_colored(COLOR_WHITE, "  🔐 Segurança:          ");
    switch (g_shared_state->security.mode) {
        case SECURITY_DISARMED:
            print_colored(COLOR_GREEN, "DESARMADO\n");
            break;
        case SECURITY_ARMED:
            print_colored(COLOR_YELLOW, "ARMADO\n");
            break;
        case SECURITY_ALARM:
            print_colored(COLOR_RED, "ALARME ATIVO\n");
            break;
        default:
            print_colored(COLOR_RED, "DESCONHECIDO\n");
            break;
    }

    // Clima
    print_colored(COLOR_WHITE, "  🌡 Temperatura Atual:  ");
    print_colored(COLOR_CYAN, "%.1f°C", g_shared_state->climate.current_temperature);
    print_colored(COLOR_WHITE, "  | Alvo: ");
    print_colored(COLOR_CYAN, "%.1f°C\n", g_shared_state->climate.target_temperature);

    print_colored(COLOR_WHITE, "  💨 HVAC:               ");
    if (g_shared_state->climate.hvac_active) {
        print_colored(COLOR_GREEN, "ATIVO (%d/3)\n", g_shared_state->climate.fan_speed);
    } else {
        print_colored(COLOR_GRAY, "INATIVO\n");
    }

    int lights_on = 0;
    for (int i = 0; i < MAX_ROOMS; i++) {
        if (g_shared_state->lights[i].is_on) {
            lights_on++;
        }
    }

    print_colored(COLOR_WHITE, "  💡 Luzes ativas:       ");
    if (lights_on > 0) {
        print_colored(COLOR_YELLOW, "%d de %d\n", lights_on, MAX_ROOMS);
    } else {
        print_colored(COLOR_GRAY, "nenhuma\n");
    }

    print_colored(COLOR_WHITE, "  ⚡ Consumo Atual:      ");
    print_colored(COLOR_YELLOW, "%4dW", g_shared_state->energy.total_consumption);
    print_colored(COLOR_WHITE, "  | Solar: ");
    if (g_shared_state->energy.solar_generation > 0) {
        print_colored(COLOR_GREEN, "%4dW\n", g_shared_state->energy.solar_generation);
    } else {
        print_colored(COLOR_GRAY, "   0W\n");
    }

    print_colored(COLOR_WHITE, "  🛡  Modo Eco:          ");
    if (g_shared_state->energy.energy_saving_mode) {
        print_colored(COLOR_GREEN, "ATIVO\n");
    } else {
        print_colored(COLOR_GRAY, "INATIVO\n");
    }

    printf("\n");

    // Status das tarefas
    print_colored(COLOR_YELLOW, "  [ TAREFAS DO SISTEMA ]\n\n");
    
    for (int i = 0; i < g_task_count; i++) {
        char state_text[32];
        const char* state_symbol = "■";
        const char* state_color = COLOR_GRAY;
        describe_task_status(&g_tasks[i], state_text, sizeof(state_text),
                             &state_symbol, &state_color);

        printf("    %s ", state_symbol);
        print_colored(state_color, "%-20s", g_tasks[i].name);
        print_colored(state_color, " [%s]", state_text);

        if (g_tasks[i].is_periodic) {
            print_colored(COLOR_CYAN, " (Periódica: %dms)", g_tasks[i].period_ms);
        } else {
            print_colored(COLOR_CYAN, " (Reativa)");
        }

        if (g_tasks[i].enabled) {
            double delta = difftime(time(NULL), g_tasks[i].last_execution);
            print_colored(COLOR_GRAY, "  Δt=%.1fs", delta);
        }

        printf("\n");
    }

    printf("\n");
}

void display_security_panel(void) {
    if (!g_shared_state) return;

    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                           PAINEL DE SEGURANÇA                            ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    // Modo de segurança
    const char* mode_color;
    const char* mode_text;
    const char* mode_icon;
    
    switch (g_shared_state->security.mode) {
        case SECURITY_DISARMED:
            mode_color = COLOR_GREEN;
            mode_text = "DESARMADO";
            mode_icon = SYMBOL_UNLOCK;
            break;
        case SECURITY_ARMED:
            mode_color = COLOR_YELLOW;
            mode_text = "ARMADO   ";
            mode_icon = SYMBOL_LOCK;
            break;
        case SECURITY_ALARM:
            mode_color = COLOR_RED;
            mode_text = "ALARME!  ";
            mode_icon = "🚨";
            break;
        default:
            mode_color = COLOR_WHITE;
            mode_text = "ERRO     ";
            mode_icon = SYMBOL_WARN;
    }
    
    printf("  %s  Modo: ", mode_icon);
    print_colored(mode_color, "%s\n\n", mode_text);
    
    // Sensores
    print_colored(COLOR_WHITE, "  [ SENSORES ]\n\n");
    
    printf("    🚪 Porta Frontal:  ");
    if (g_shared_state->security.front_door.is_open) {
        print_colored(COLOR_RED, "ABERTA   %s\n", SYMBOL_WARN);
    } else {
        print_colored(COLOR_GREEN, "FECHADA  %s\n", SYMBOL_CHECK);
    }
    
    printf("    🚪 Porta Traseira: ");
    if (g_shared_state->security.back_door.is_open) {
        print_colored(COLOR_RED, "ABERTA   %s\n", SYMBOL_WARN);
    } else {
        print_colored(COLOR_GREEN, "FECHADA  %s\n", SYMBOL_CHECK);
    }
    
    printf("    🪟 Janela:         ");
    if (g_shared_state->security.window.is_open) {
        print_colored(COLOR_RED, "ABERTA   %s\n", SYMBOL_WARN);
    } else {
        print_colored(COLOR_GREEN, "FECHADA  %s\n", SYMBOL_CHECK);
    }
    
    printf("    👤 Movimento:      ");
    if (g_shared_state->security.motion_detected) {
        print_colored(COLOR_RED, "DETECTADO %s\n", SYMBOL_WARN);
    } else {
        print_colored(COLOR_GREEN, "NENHUM   %s\n", SYMBOL_CHECK);
    }
    
    printf("\n");

    // Tentativas de acesso
    if (g_shared_state->security.failed_access_attempts > 0) {
        print_colored(COLOR_YELLOW, "  %s Tentativas Falhas: %d\n\n",
                     SYMBOL_WARN, g_shared_state->security.failed_access_attempts);
    }

    print_colored(COLOR_WHITE, "  ⚡ Consumo Segurança:  ");
    print_colored(COLOR_YELLOW, "%dW\n", g_shared_state->energy.security_consumption);

    print_colored(COLOR_WHITE, "  🔋 Integridade do sistema: ");
    if (g_shared_state->security.alarm_active) {
        print_colored(COLOR_RED, "Alarme acionado\n");
    } else if (g_shared_state->security.mode == SECURITY_ARMED) {
        print_colored(COLOR_GREEN, "Perímetro protegido\n");
    } else {
        print_colored(COLOR_GRAY, "Monitoramento passivo\n");
    }
}

void handle_security_panel_menu(void) {
    if (!g_shared_state) return;

    bool can_control = user_has_min_role(USER_ROLE_OPERATOR);

    while (1) {
        clear_screen();
        display_banner();
        display_user_info();
        display_security_panel();

        print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                     AÇÕES DO PAINEL DE SEGURANÇA                         ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        if (!can_control) {
            print_colored(COLOR_YELLOW, "  Modo somente leitura. Solicite elevação para interagir.\n\n");
        }

        print_colored(COLOR_WHITE, "  [1] Alternar modo armado/desarmado\n");
        print_colored(COLOR_WHITE, "  [2] Abrir/fechar porta frontal\n");
        print_colored(COLOR_WHITE, "  [3] Abrir/fechar porta traseira\n");
        print_colored(COLOR_WHITE, "  [4] Abrir/fechar janela principal\n");
        print_colored(COLOR_WHITE, "  [5] Acionar/silenciar alarme\n");
        print_colored(COLOR_WHITE, "  [6] Simular movimento detectado\n");
        print_colored(COLOR_WHITE, "  [7] Registrar tentativa de acesso indevida\n");
        print_colored(COLOR_WHITE, "  [8] Normalizar e limpar incidentes\n");
        print_colored(COLOR_WHITE, "  [0] Voltar\n\n  Escolha uma opção: ");

        char input[32];
        if (!fgets(input, sizeof(input), stdin)) {
            return;
        }
        strip_newline(input);
        int choice = atoi(input);

        if (choice == 0) {
            return;
        }

        if (!can_control && choice != 0) {
            print_colored(COLOR_RED, "\n  Permissão insuficiente para executar ações.\n");
            wait_for_enter();
            continue;
        }

        switch (choice) {
            case 1: {
                if (g_shared_state->security.mode == SECURITY_DISARMED) {
                    g_shared_state->security.mode = SECURITY_ARMED;
                    log_message(LOG_SECURITY, "Sistema armado manualmente");
                    increment_event_counter();
                    print_colored(COLOR_GREEN, "\n  %s Sistema armado com sucesso.\n", SYMBOL_CHECK);
                } else if (g_shared_state->security.mode == SECURITY_ARMED) {
                    g_shared_state->security.mode = SECURITY_DISARMED;
                    g_shared_state->security.motion_detected = false;
                    log_message(LOG_SECURITY, "Sistema desarmado manualmente");
                    increment_event_counter();
                    print_colored(COLOR_GREEN, "\n  %s Sistema desarmado.\n", SYMBOL_CHECK);
                } else {
                    g_shared_state->security.alarm_active = false;
                    g_shared_state->security.mode = SECURITY_DISARMED;
                    log_message(LOG_SECURITY, "Alarme silenciado e sistema desarmado");
                    increment_event_counter();
                    print_colored(COLOR_GREEN, "\n  %s Alarme desativado e sistema desarmado.\n", SYMBOL_CHECK);
                }
                wait_for_enter();
                break;
            }
            case 2:
            case 3:
            case 4: {
                DoorSensor* sensor = NULL;
                const char* nome = NULL;
                if (choice == 2) {
                    sensor = &g_shared_state->security.front_door;
                    nome = "porta frontal";
                } else if (choice == 3) {
                    sensor = &g_shared_state->security.back_door;
                    nome = "porta traseira";
                } else {
                    sensor = &g_shared_state->security.window;
                    nome = "janela";
                }

                sensor->is_open = !sensor->is_open;
                sensor->last_change = time(NULL);
                increment_event_counter();

                if (sensor->is_open) {
                    char log_entry[128];
                    snprintf(log_entry, sizeof(log_entry), "%s aberta manualmente", nome);
                    log_message(LOG_SECURITY, "%s", log_entry);
                    print_colored(COLOR_YELLOW, "\n  %s %s aberta.\n", SYMBOL_WARN, nome);
                    if (g_shared_state->security.mode == SECURITY_ARMED) {
                        trigger_security_alarm("Alarme disparado: perímetro violado manualmente");
                    }
                } else {
                    char log_entry[128];
                    snprintf(log_entry, sizeof(log_entry), "%s fechada", nome);
                    log_message(LOG_SECURITY, "%s", log_entry);
                    print_colored(COLOR_GREEN, "\n  %s %s fechada.\n", SYMBOL_CHECK, nome);
                }

                wait_for_enter();
                break;
            }
            case 5: {
                if (g_shared_state->security.alarm_active) {
                    g_shared_state->security.alarm_active = false;
                    if (g_shared_state->security.mode == SECURITY_ALARM) {
                        g_shared_state->security.mode = SECURITY_DISARMED;
                    }
                    log_message(LOG_SECURITY, "Alarme silenciado manualmente");
                    increment_event_counter();
                    print_colored(COLOR_GREEN, "\n  %s Alarme silenciado.\n", SYMBOL_CHECK);
                } else {
                    trigger_security_alarm("Alarme acionado manualmente");
                    print_colored(COLOR_RED, "\n  %s Sirene ativada manualmente!\n", SYMBOL_WARN);
                }
                wait_for_enter();
                break;
            }
            case 6: {
                g_shared_state->security.motion_detected =
                    !g_shared_state->security.motion_detected;
                increment_event_counter();

                if (g_shared_state->security.motion_detected) {
                    log_message(LOG_SECURITY, "Movimento manualmente sinalizado");
                    print_colored(COLOR_YELLOW, "\n  Movimento marcado no sensor.\n");
                    if (g_shared_state->security.mode == SECURITY_ARMED) {
                        trigger_security_alarm("Movimento detectado com sistema armado");
                    }
                } else {
                    log_message(LOG_SECURITY, "Sensor de movimento resetado");
                    print_colored(COLOR_GREEN, "\n  Sensor de movimento normalizado.\n");
                }
                wait_for_enter();
                break;
            }
            case 7: {
                char origem[64];
                print_colored(COLOR_WHITE, "\n  Identificação da tentativa (opcional): ");
                if (fgets(origem, sizeof(origem), stdin)) {
                    strip_newline(origem);
                } else {
                    strcpy(origem, "desconhecido");
                }

                if (strlen(origem) == 0) {
                    strcpy(origem, "desconhecido");
                }

                g_shared_state->security.failed_access_attempts++;
                increment_event_counter();

                log_message(LOG_SECURITY, "Tentativa de acesso negada (%s). Total: %d",
                           origem, g_shared_state->security.failed_access_attempts);
                print_colored(COLOR_YELLOW,
                              "\n  %s Tentativa registrada. Total: %d.\n",
                              SYMBOL_WARN, g_shared_state->security.failed_access_attempts);

                if (g_shared_state->security.failed_access_attempts >= 3 &&
                    g_shared_state->security.mode == SECURITY_DISARMED) {
                    g_shared_state->security.mode = SECURITY_ARMED;
                    log_message(LOG_SECURITY,
                                "Sistema armado automaticamente após múltiplas tentativas falhas");
                    print_colored(COLOR_RED,
                                  "  %s Sistema armado automaticamente por segurança.\n",
                                  SYMBOL_WARN);
                }

                if (g_shared_state->security.failed_access_attempts >= 5) {
                    trigger_security_alarm("Alarme acionado após várias tentativas de acesso");
                }

                wait_for_enter();
                break;
            }
            case 8: {
                g_shared_state->security.failed_access_attempts = 0;
                g_shared_state->security.motion_detected = false;
                g_shared_state->security.front_door.is_open = false;
                g_shared_state->security.back_door.is_open = false;
                g_shared_state->security.window.is_open = false;
                g_shared_state->security.alarm_active = false;
                g_shared_state->security.mode = SECURITY_DISARMED;
                log_message(LOG_SECURITY, "Painel de segurança normalizado");
                increment_event_counter();
                print_colored(COLOR_GREEN, "\n  %s Estado de segurança restaurado.\n", SYMBOL_CHECK);
                wait_for_enter();
                break;
            }
            default:
                print_colored(COLOR_RED, "\n  Opção inválida!\n");
                wait_for_enter();
                break;
        }
    }
}

void display_climate_panel(void) {
    if (!g_shared_state) return;

    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                        CONTROLE DE CLIMATIZAÇÃO                          ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    // Temperatura
    printf("  %s Temperatura Atual:  ", SYMBOL_TEMP);
    
    float temp = g_shared_state->climate.current_temperature;
    if (temp < 18.0f) {
        print_colored(COLOR_BLUE, "%.1f°C (Frio)\n", temp);
    } else if (temp > 26.0f) {
        print_colored(COLOR_RED, "%.1f°C (Quente)\n", temp);
    } else {
        print_colored(COLOR_GREEN, "%.1f°C (Confortável)\n", temp);
    }
    
    printf("  🎯 Temperatura Alvo:   ");
    print_colored(COLOR_CYAN, "%.1f°C\n\n", g_shared_state->climate.target_temperature);
    
    // Status do HVAC
    print_colored(COLOR_WHITE, "  [ SISTEMA HVAC ]\n\n");
    
    printf("    Status:  ");
    if (g_shared_state->climate.hvac_active) {
        print_colored(COLOR_GREEN, "ATIVO    ");
        display_loading_bar(g_shared_state->climate.fan_speed * 33);
        printf("\n");
        printf("    Velocidade do Ventilador: ");
        print_colored(COLOR_CYAN, "%d/3\n", g_shared_state->climate.fan_speed);
    } else {
        print_colored(COLOR_GRAY, "INATIVO\n");
    }

    print_colored(COLOR_WHITE, "    Controle Manual: ");
    if (g_shared_state->climate.manual_override) {
        time_t now = time(NULL);
        int remaining = (int)difftime(g_shared_state->climate.manual_override_until, now);
        if (remaining < 0) remaining = 0;
        print_colored(COLOR_YELLOW, "Ativo (%ds restantes)\n", remaining);
    } else {
        print_colored(COLOR_GREEN, "Automático\n");
    }

    print_colored(COLOR_WHITE, "    Consumo HVAC: ");
    print_colored(COLOR_YELLOW, "%dW\n", g_shared_state->energy.climate_consumption);

    printf("\n");
}

void handle_climate_control_menu(void) {
    if (!g_shared_state) return;

    bool can_control = user_has_min_role(USER_ROLE_OPERATOR);

    while (1) {
        clear_screen();
        display_banner();
        display_user_info();
        display_climate_panel();

        print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                       AÇÕES DE CONTROLE DE CLIMA                         ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        if (!can_control) {
            print_colored(COLOR_YELLOW, "  Visualização apenas. Efetue login como operador para alterar.\n\n");
        }

        print_colored(COLOR_WHITE, "  [1] Ajustar temperatura alvo\n");
        print_colored(COLOR_WHITE, "  [2] Ligar/desligar HVAC\n");
        print_colored(COLOR_WHITE, "  [3] Ajustar velocidade do ventilador\n");
        print_colored(COLOR_WHITE, "  [4] Aplicar perfil rápido (Eco/Conforto/Turbo)\n");
        print_colored(COLOR_WHITE, "  [5] Liberar controle automático\n");
        print_colored(COLOR_WHITE, "  [0] Voltar\n\n  Escolha uma opção: ");

        char input[32];
        if (!fgets(input, sizeof(input), stdin)) {
            return;
        }
        strip_newline(input);
        int choice = atoi(input);

        if (choice == 0) {
            return;
        }

        if (!can_control) {
            print_colored(COLOR_RED, "\n  Permissão insuficiente para controlar climatização.\n");
            wait_for_enter();
            continue;
        }

        switch (choice) {
            case 1: {
                print_colored(COLOR_WHITE, "\n  Nova temperatura alvo (°C): ");
                if (!fgets(input, sizeof(input), stdin)) {
                    return;
                }
                strip_newline(input);
                float new_target = atof(input);
                if (new_target < 10.0f || new_target > 35.0f) {
                    print_colored(COLOR_RED, "\n  Valor fora do intervalo (10°C - 35°C).\n");
                    wait_for_enter();
                    break;
                }

                g_shared_state->climate.target_temperature = new_target;
                set_climate_override(180);
                increment_event_counter();
                log_message(LOG_INFO, "Temperatura alvo ajustada para %.1f°C", new_target);
                print_colored(COLOR_GREEN, "\n  %s Temperatura alvo definida para %.1f°C.\n",
                              SYMBOL_CHECK, new_target);
                wait_for_enter();
                break;
            }
            case 2: {
                g_shared_state->climate.hvac_active = !g_shared_state->climate.hvac_active;
                if (g_shared_state->climate.hvac_active && g_shared_state->climate.fan_speed == 0) {
                    g_shared_state->climate.fan_speed = 2;
                }
                set_climate_override(180);
                increment_event_counter();
                log_message(LOG_INFO, "HVAC %s manualmente",
                           g_shared_state->climate.hvac_active ? "ativado" : "desativado");
                print_colored(g_shared_state->climate.hvac_active ? COLOR_GREEN : COLOR_GRAY,
                              "\n  HVAC %s.\n",
                              g_shared_state->climate.hvac_active ? "ativado" : "desligado");
                wait_for_enter();
                break;
            }
            case 3: {
                if (!g_shared_state->climate.hvac_active) {
                    print_colored(COLOR_RED, "\n  Ligue o HVAC antes de alterar a velocidade.\n");
                    wait_for_enter();
                    break;
                }

                print_colored(COLOR_WHITE, "\n  Velocidade desejada (1-3): ");
                if (!fgets(input, sizeof(input), stdin)) {
                    return;
                }
                strip_newline(input);
                int new_speed = clamp(atoi(input), 1, 3);
                g_shared_state->climate.fan_speed = new_speed;
                set_climate_override(180);
                increment_event_counter();
                log_message(LOG_INFO, "Velocidade do ventilador ajustada para %d", new_speed);
                print_colored(COLOR_GREEN, "\n  %s Ventilador ajustado para %d/3.\n", SYMBOL_CHECK, new_speed);
                wait_for_enter();
                break;
            }
            case 4: {
                print_colored(COLOR_WHITE, "\n  Perfil rápido:\n");
                print_colored(COLOR_WHITE, "    [1] Eco (economia máxima)\n");
                print_colored(COLOR_WHITE, "    [2] Conforto (padrão)\n");
                print_colored(COLOR_WHITE, "    [3] Turbo (resfriar/aquecer rápido)\n");
                print_colored(COLOR_WHITE, "  Escolha: ");
                if (!fgets(input, sizeof(input), stdin)) {
                    return;
                }
                strip_newline(input);
                int profile = atoi(input);

                if (profile == 1) {
                    g_shared_state->energy.energy_saving_mode = true;
                    if (g_shared_state->climate.hvac_active && g_shared_state->climate.fan_speed > 1) {
                        g_shared_state->climate.fan_speed = 1;
                    }
                    g_shared_state->climate.target_temperature =
                        clampf(g_shared_state->climate.target_temperature + 1.0f, 16.0f, 30.0f);
                    set_climate_override(240);
                    log_message(LOG_INFO, "Perfil Eco ativado - alvo %.1f°C",
                               g_shared_state->climate.target_temperature);
                    print_colored(COLOR_GREEN, "\n  %s Perfil Eco aplicado.\n", SYMBOL_CHECK);
                } else if (profile == 2) {
                    g_shared_state->energy.energy_saving_mode = false;
                    g_shared_state->climate.target_temperature = g_config.target_temperature;
                    set_climate_override(180);
                    log_message(LOG_INFO, "Perfil Conforto ativado - alvo %.1f°C",
                               g_shared_state->climate.target_temperature);
                    print_colored(COLOR_GREEN, "\n  %s Perfil Conforto aplicado.\n", SYMBOL_CHECK);
                } else if (profile == 3) {
                    g_shared_state->climate.hvac_active = true;
                    g_shared_state->climate.fan_speed = 3;
                    g_shared_state->climate.target_temperature =
                        clampf(g_shared_state->climate.current_temperature - 2.0f, 16.0f, 28.0f);
                    set_climate_override(240);
                    g_shared_state->energy.energy_saving_mode = false;
                    log_message(LOG_INFO, "Perfil Turbo ativado - alvo %.1f°C",
                               g_shared_state->climate.target_temperature);
                    print_colored(COLOR_RED, "\n  %s Perfil Turbo em execução!\n", SYMBOL_FIRE);
                } else {
                    print_colored(COLOR_RED, "\n  Perfil inválido.\n");
                    wait_for_enter();
                    break;
                }

                increment_event_counter();
                wait_for_enter();
                break;
            }
            case 5: {
                g_shared_state->climate.manual_override = false;
                g_shared_state->climate.manual_override_until = 0;
                log_message(LOG_INFO, "Controle automático do clima reativado");
                print_colored(COLOR_GREEN, "\n  %s Automação reassumiu o controle térmico.\n", SYMBOL_CHECK);
                wait_for_enter();
                break;
            }
            default:
                print_colored(COLOR_RED, "\n  Opção inválida!\n");
                wait_for_enter();
                break;
        }
    }
}

void display_energy_panel(void) {
    if (!g_shared_state) return;

    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                        GERENCIAMENTO DE ENERGIA                          ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    // Consumo
    printf("  %s Consumo Total:      ", SYMBOL_ENERGY);
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.total_consumption);
    
    printf("  ☀️  Geração Solar:     ");
    if (g_shared_state->energy.solar_generation > 0) {
        print_colored(COLOR_GREEN, "%4dW\n", g_shared_state->energy.solar_generation);
    } else {
        print_colored(COLOR_GRAY, "  0W (Noite)\n");
    }
    
    // Balanço energético
    int balance = g_shared_state->energy.solar_generation - g_shared_state->energy.total_consumption;
    printf("  📊 Balanço:            ");
    if (balance > 0) {
        print_colored(COLOR_GREEN, "+%4dW (Excedente)\n", balance);
    } else if (balance < 0) {
        print_colored(COLOR_RED, " %4dW (Déficit)\n", balance);
    } else {
        print_colored(COLOR_YELLOW, "   0W (Equilibrado)\n");
    }

    print_colored(COLOR_WHITE, "\n  Distribuição de Consumo:\n\n");
    print_colored(COLOR_WHITE, "    ⚙️  Carga Essencial:      ");
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.base_load);
    print_colored(COLOR_WHITE, "    💡 Iluminação:            ");
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.lighting_consumption);
    print_colored(COLOR_WHITE, "    🌡 Climatização:          ");
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.climate_consumption);
    print_colored(COLOR_WHITE, "    🛡  Segurança:            ");
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.security_consumption);
    print_colored(COLOR_WHITE, "    🔌 Dispositivos Extras:   ");
    print_colored(COLOR_YELLOW, "%4dW\n", g_shared_state->energy.auxiliary_consumption);

    int top_value = 0;
    const char* top_label = describe_top_energy_consumer(&top_value);
    print_colored(COLOR_WHITE, "\n  🔎 Maior consumo atual: ");
    print_colored(COLOR_MAGENTA, "%s", top_label);
    print_colored(COLOR_WHITE, " (%dW)\n\n", top_value);

    print_colored(COLOR_WHITE, "  🛡  Modo Economia:     ");
    if (g_shared_state->energy.energy_saving_mode) {
        print_colored(COLOR_GREEN, "ATIVO\n");
    } else {
        print_colored(COLOR_GRAY, "INATIVO\n");
    }

    print_colored(COLOR_WHITE, "  🔌 Conectado à Rede:  ");
    if (g_shared_state->energy.grid_connected) {
        print_colored(COLOR_GREEN, "SIM\n");
    } else {
        print_colored(COLOR_YELLOW, "NÃO (modo ilhado)\n");
    }

    if (g_shared_state->energy.manual_load > 0) {
        print_colored(COLOR_WHITE, "  ⚙️  Carga Extra Ativa: ");
        print_colored(COLOR_RED, "%dW\n", g_shared_state->energy.manual_load);
    }

    printf("\n");

    // Bateria
    print_colored(COLOR_WHITE, "  [ BATERIA ]\n\n");
    printf("    Nível: ");
    display_loading_bar(g_shared_state->energy.battery_level);
    printf("\n");
    
    printf("    Status: ");
    if (g_shared_state->energy.battery_level > 80) {
        print_colored(COLOR_GREEN, "Totalmente Carregada\n");
    } else if (g_shared_state->energy.battery_level > 50) {
        print_colored(COLOR_CYAN, "Carregando\n");
    } else if (g_shared_state->energy.battery_level > 20) {
        print_colored(COLOR_YELLOW, "Nível Médio\n");
    } else {
        print_colored(COLOR_RED, "Nível Crítico! %s\n", SYMBOL_WARN);
    }
    
    printf("\n");
}

void display_lights_panel(void) {
    if (!g_shared_state) return;

    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                         CONTROLE DE ILUMINAÇÃO                           ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

    for (int i = 0; i < MAX_ROOMS; i++) {
        printf("  %s %-15s  ", SYMBOL_LIGHT, get_room_name(i));

        if (g_shared_state->lights[i].is_on) {
            print_colored(COLOR_YELLOW, "LIGADA   ");
            printf("Brilho: ");
            display_loading_bar(g_shared_state->lights[i].brightness);
            printf("\n");
            print_colored(COLOR_WHITE, "    Consumo estimado: ");
            print_colored(COLOR_YELLOW, "%dW\n", estimate_light_draw(g_shared_state->lights[i].brightness));
            printf("\n");
        } else {
            print_colored(COLOR_GRAY, "DESLIGADA\n");
        }
    }

    printf("\n");
}

void handle_energy_management_menu(void) {
    if (!g_shared_state) return;

    bool can_control = user_has_min_role(USER_ROLE_OPERATOR);

    while (1) {
        clear_screen();
        display_banner();
        display_user_info();
        display_energy_panel();

        print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                      AÇÕES DE GERENCIAMENTO DE ENERGIA                   ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        if (!can_control) {
            print_colored(COLOR_YELLOW, "  Painel em modo observação.\n\n");
        }

        print_colored(COLOR_WHITE, "  [1] Alternar modo economia de energia\n");
        print_colored(COLOR_WHITE, "  [2] Executar auditoria de consumo\n");
        print_colored(COLOR_WHITE, "  [3] Alternar carga pesada simulada\n");
        print_colored(COLOR_WHITE, "  [4] Alternar conexão com a rede elétrica\n");
        print_colored(COLOR_WHITE, "  [0] Voltar\n\n  Escolha uma opção: ");

        char input[32];
        if (!fgets(input, sizeof(input), stdin)) {
            return;
        }
        strip_newline(input);
        int choice = atoi(input);

        if (choice == 0) {
            return;
        }

        if (!can_control) {
            print_colored(COLOR_RED, "\n  Somente operadores podem alterar o gerenciamento de energia.\n");
            wait_for_enter();
            continue;
        }

        switch (choice) {
            case 1: {
                g_shared_state->energy.energy_saving_mode =
                    !g_shared_state->energy.energy_saving_mode;

                if (g_shared_state->energy.energy_saving_mode) {
                    for (int i = 0; i < MAX_ROOMS; i++) {
                        if (g_shared_state->lights[i].is_on &&
                            g_shared_state->lights[i].brightness > 60) {
                            g_shared_state->lights[i].brightness = 60;
                        }
                    }
                    if (g_shared_state->climate.hvac_active &&
                        g_shared_state->climate.fan_speed > 1) {
                        g_shared_state->climate.fan_speed = 1;
                    }
                    g_shared_state->climate.target_temperature =
                        clampf(g_shared_state->climate.target_temperature + 0.5f, 16.0f, 30.0f);
                    set_climate_override(240);
                    log_message(LOG_INFO, "Modo economia de energia ativado");
                    print_colored(COLOR_GREEN, "\n  %s Modo economia ativado.\n", SYMBOL_CHECK);
                } else {
                    g_shared_state->climate.target_temperature = g_config.target_temperature;
                    log_message(LOG_INFO, "Modo economia de energia desativado");
                    print_colored(COLOR_GRAY, "\n  %s Modo economia desativado.\n", SYMBOL_INFO);
                }

                increment_event_counter();
                wait_for_enter();
                break;
            }
            case 2: {
                int top_value = 0;
                const char* top_label = describe_top_energy_consumer(&top_value);
                log_message(LOG_INFO, "Auditoria de energia aponta maior consumo em '%s' (%dW)",
                           top_label, top_value);
                print_colored(COLOR_WHITE, "\n  🔎 Auditoria rápida:\n");
                print_colored(COLOR_MAGENTA, "    %s é o maior consumidor atual (%dW).\n",
                              top_label, top_value);

                if (strcmp(top_label, "Iluminação") == 0) {
                    print_colored(COLOR_YELLOW,
                                  "    Sugestão: reduza o brilho em cômodos pouco utilizados.\n");
                } else if (strcmp(top_label, "Climatização") == 0) {
                    print_colored(COLOR_YELLOW,
                                  "    Sugestão: feche portas/janelas e avalie o modo Eco.\n");
                } else if (strcmp(top_label, "Segurança") == 0) {
                    print_colored(COLOR_YELLOW,
                                  "    Sugestão: verifique alarmes ou sensores acionados.\n");
                }

                wait_for_enter();
                break;
            }
            case 3: {
                if (g_shared_state->energy.manual_load > 0) {
                    g_shared_state->energy.manual_load = 0;
                    log_message(LOG_INFO, "Carga pesada desconectada do sistema");
                    print_colored(COLOR_GREEN, "\n  %s Carga pesada removida.\n", SYMBOL_CHECK);
                } else {
                    g_shared_state->energy.manual_load = 350;
                    log_message(LOG_INFO, "Carga pesada conectada (simulação de carregador VE)");
                    print_colored(COLOR_RED, "\n  %s Carga pesada conectada (350W).\n", SYMBOL_WARN);
                }
                increment_event_counter();
                wait_for_enter();
                break;
            }
            case 4: {
                g_shared_state->energy.grid_connected = !g_shared_state->energy.grid_connected;
                if (g_shared_state->energy.grid_connected) {
                    log_message(LOG_INFO, "Sistema reconectado à rede elétrica");
                    print_colored(COLOR_GREEN, "\n  %s Rede elétrica restabelecida.\n", SYMBOL_CHECK);
                } else {
                    log_message(LOG_WARNING, "Operação em modo ilhado ativada");
                    print_colored(COLOR_YELLOW, "\n  %s Operando desconectado da rede.\n", SYMBOL_WARN);
                }
                increment_event_counter();
                wait_for_enter();
                break;
            }
            default:
                print_colored(COLOR_RED, "\n  Opção inválida!\n");
                wait_for_enter();
                break;
        }
    }
}

void handle_lights_control_menu(void) {
    if (!g_shared_state) return;

    if (!user_has_min_role(USER_ROLE_OPERATOR)) {
        print_colored(COLOR_RED, "\n  Permissão negada: apenas operadores ou administradores podem controlar as luzes.\n");
        wait_for_enter();
        return;
    }

    while (1) {
        clear_screen();
        display_banner();
        display_lights_panel();

        print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                       AÇÕES DE CONTROLE DE ILUMINAÇÃO                     ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        print_colored(COLOR_WHITE, "  [1] Alternar luz de um cômodo\n");
        print_colored(COLOR_WHITE, "  [2] Ajustar brilho de um cômodo\n");
        print_colored(COLOR_WHITE, "  [3] Ligar todas as luzes\n");
        print_colored(COLOR_WHITE, "  [4] Apagar todas as luzes\n");
        print_colored(COLOR_WHITE, "  [0] Voltar\n\n  Escolha uma opção: ");

        char input[16];
        if (!fgets(input, sizeof(input), stdin)) {
            return;
        }

        strip_newline(input);
        int choice = atoi(input);

        if (choice == 0) {
            return;
        }

        switch (choice) {
            case 1: {
                int room = prompt_room_selection();
                if (room < 0) {
                    print_colored(COLOR_YELLOW, "\n  Operação cancelada.\n");
                    wait_for_enter();
                    break;
                }

                bool new_state = !g_shared_state->lights[room].is_on;
                g_shared_state->lights[room].is_on = new_state;
                if (new_state && g_shared_state->lights[room].brightness == 0) {
                    g_shared_state->lights[room].brightness = 50;
                }

                increment_event_counter();

                log_message(LOG_SYSTEM, "%s luz na %s", new_state ? "Ligando" : "Desligando", get_room_name(room));
                print_colored(COLOR_GREEN, "\n  %s Luz da %s %s.\n", SYMBOL_CHECK,
                              get_room_name(room), new_state ? "ligada" : "desligada");
                wait_for_enter();
                break;
            }
            case 2: {
                int room = prompt_room_selection();
                if (room < 0) {
                    print_colored(COLOR_YELLOW, "\n  Operação cancelada.\n");
                    wait_for_enter();
                    break;
                }

                int brightness = prompt_brightness();
                if (brightness < 0) {
                    print_colored(COLOR_RED, "\n  Valor inválido.\n");
                    wait_for_enter();
                    break;
                }

                g_shared_state->lights[room].brightness = brightness;
                g_shared_state->lights[room].is_on = brightness > 0;

                increment_event_counter();

                log_message(LOG_SYSTEM, "Ajustando brilho da %s para %d%%", get_room_name(room), brightness);
                print_colored(COLOR_GREEN, "\n  %s Brilho ajustado para %d%%.\n", SYMBOL_CHECK, brightness);
                wait_for_enter();
                break;
            }
            case 3: {
                for (int i = 0; i < MAX_ROOMS; i++) {
                    g_shared_state->lights[i].is_on = true;
                    if (g_shared_state->lights[i].brightness == 0) {
                        g_shared_state->lights[i].brightness = 60;
                    }
                }
                increment_event_counter();
                log_message(LOG_SYSTEM, "Todas as luzes foram ligadas manualmente");
                print_colored(COLOR_GREEN, "\n  %s Todas as luzes foram ligadas.\n", SYMBOL_CHECK);
                wait_for_enter();
                break;
            }
            case 4: {
                for (int i = 0; i < MAX_ROOMS; i++) {
                    g_shared_state->lights[i].is_on = false;
                }
                increment_event_counter();
                log_message(LOG_SYSTEM, "Todas as luzes foram desligadas manualmente");
                print_colored(COLOR_GREEN, "\n  %s Todas as luzes foram desligadas.\n", SYMBOL_CHECK);
                wait_for_enter();
                break;
            }
            default:
                print_colored(COLOR_RED, "\n  Opção inválida!\n");
                wait_for_enter();
                break;
        }
    }
}

void handle_task_management_menu(void) {
    if (!user_has_min_role(USER_ROLE_ADMIN)) {
        print_colored(COLOR_RED, "\n  Permissão negada: apenas administradores podem gerenciar tarefas.\n");
        wait_for_enter();
        return;
    }

    while (1) {
        clear_screen();
        display_banner();

        print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
        print_colored(COLOR_CYAN, "║                           GERENCIAMENTO DE TAREFAS                        ║\n");
        print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

        render_task_overview();

        print_colored(COLOR_WHITE, "\n  [1] Pausar tarefa\n");
        print_colored(COLOR_WHITE, "  [2] Retomar tarefa\n");
        print_colored(COLOR_WHITE, "  [0] Voltar\n\n  Escolha uma opção: ");

        char input[16];
        if (!fgets(input, sizeof(input), stdin)) {
            return;
        }
        strip_newline(input);
        int choice = atoi(input);

        if (choice == 0) {
            return;
        }

        if (choice == 1 || choice == 2) {
            print_colored(COLOR_WHITE, "\n  Informe o número da tarefa: ");
            if (!fgets(input, sizeof(input), stdin)) {
                return;
            }
            strip_newline(input);
            int index = atoi(input) - 1;

            if (index < 0 || index >= g_task_count) {
                print_colored(COLOR_RED, "\n  Tarefa inválida.\n");
                wait_for_enter();
                continue;
            }

            Task* task = &g_tasks[index];
            bool want_enable = (choice == 2);

            if (want_enable == task->enabled) {
                print_colored(COLOR_YELLOW, "\n  Nenhuma alteração necessária; a tarefa já está %s.\n",
                             task->enabled ? "ativa" : "pausada");
                wait_for_enter();
                continue;
            }

            set_task_enabled(task, want_enable);
            print_colored(COLOR_GREEN, "\n  %s Tarefa '%s' %s.\n", SYMBOL_CHECK,
                          task->name, want_enable ? "reativada" : "pausada");
            wait_for_enter();
        } else {
            print_colored(COLOR_RED, "\n  Opção inválida!\n");
            wait_for_enter();
        }
    }
}

void display_main_menu(void) {
    clear_screen();
    display_banner();

    display_user_info();

    print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                              MENU PRINCIPAL                              ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");

    print_colored(COLOR_WHITE, "  [1] "); print_colored(COLOR_CYAN, "Status do Sistema\n");
    print_colored(COLOR_WHITE, "  [2] "); print_colored(COLOR_CYAN, "Painel de Segurança\n");
    print_colored(COLOR_WHITE, "  [3] "); print_colored(COLOR_CYAN, "Controle de Climatização\n");
    print_colored(COLOR_WHITE, "  [4] "); print_colored(COLOR_CYAN, "Gerenciamento de Energia\n");
    print_colored(COLOR_WHITE, "  [5] "); print_colored(COLOR_CYAN, "Controle de Iluminação\n");
    print_colored(COLOR_WHITE, "  [6] "); print_colored(COLOR_CYAN, "Visualizar Logs\n");
    print_colored(COLOR_WHITE, "  [7] "); print_colored(COLOR_CYAN, "Gerenciar Tarefas\n");
    print_colored(COLOR_WHITE, "  [8] "); print_colored(COLOR_CYAN, "Trocar Usuário\n");
    print_colored(COLOR_WHITE, "  [9] "); print_colored(COLOR_CYAN, "Demonstração Automatizada\n");
    print_colored(COLOR_WHITE, "  [0] "); print_colored(COLOR_RED, "Sair\n\n");

    print_separator();
    print_colored(COLOR_WHITE, "\n  Escolha uma opção: ");
}

void handle_user_input(void) {
    char input[10];
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return;
    }

    strip_newline(input);
    int choice = atoi(input);

    switch (choice) {
        case 1:
            clear_screen();
            display_banner();
            display_user_info();
            display_system_status();
            wait_for_enter();
            break;
        case 2:
            handle_security_panel_menu();
            break;
        case 3:
            handle_climate_control_menu();
            break;
        case 4:
            handle_energy_management_menu();
            break;
        case 5:
            handle_lights_control_menu();
            break;
        case 6:
            clear_screen();
            display_banner();
            display_user_info();
            display_recent_logs(20);
            wait_for_enter();
            break;
        case 7:
            handle_task_management_menu();
            break;
        case 8:
            logout_user();
            if (!prompt_user_login()) {
                g_shutdown_requested = 1;
                if (g_shared_state) {
                    g_shared_state->system_running = false;
                }
            }
            break;
        case 9:
            run_automated_demo();
            break;
        case 0:
            g_shutdown_requested = 1;
            if (g_shared_state) {
                g_shared_state->system_running = false;
            }
            return;
        default:
            print_colored(COLOR_RED, "\n  Opção inválida!\n");
            wait_for_enter();
            break;
    }
}

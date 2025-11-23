#include "smarthome_os.h"
#include <stdarg.h>

// ==================== GERENCIAMENTO DE TAREFAS ====================

Task* create_task(const char* name, void* (*function)(void*), 
                  TaskPriority priority, bool is_periodic, int period_ms) {
    if (g_task_count >= MAX_TASKS) {
        log_message(LOG_ERROR, "Limite máximo de tarefas atingido");
        return NULL;
    }
    
    Task* task = &g_tasks[g_task_count++];
    strncpy(task->name, name, sizeof(task->name) - 1);
    task->function = function;
    task->priority = priority;
    task->state = TASK_STATE_IDLE;
    task->is_periodic = is_periodic;
    task->period_ms = period_ms;
    task->last_execution = time(NULL);
    task->enabled = true;
    
    // Cria a thread com a prioridade especificada
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    
    if (pthread_create(&task->thread_id, &attr, function, (void*)task) != 0) {
        log_message(LOG_ERROR, "Falha ao criar tarefa: %s", name);
        g_task_count--;
        pthread_attr_destroy(&attr);
        return NULL;
    }
    
    pthread_attr_destroy(&attr);
    task->state = TASK_STATE_RUNNING;
    
    log_message(LOG_SYSTEM, "Tarefa criada: %s (prioridade: %d, periódica: %s)", 
                name, priority, is_periodic ? "sim" : "não");
    
    return task;
}

void init_tasks(void) {
    // Tarefa 1: Monitor de Segurança (CRÍTICA, PERIÓDICA)
    // Verifica sensores de portas, janelas e movimento
    create_task("Security Monitor", task_security_monitor, 
                TASK_PRIORITY_CRITICAL, true, g_config.security_check_interval);
    
    // Tarefa 2: Controle de Clima (NORMAL, PERIÓDICA)
    // Ajusta temperatura e ventilação
    create_task("Climate Control", task_climate_control, 
                TASK_PRIORITY_NORMAL, true, 5000);
    
    // Tarefa 3: Gerenciador de Energia (ALTA, PERIÓDICA)
    // Monitora e otimiza consumo de energia
    create_task("Energy Manager", task_energy_manager, 
                TASK_PRIORITY_HIGH, true, 3000);
    
    // Tarefa 4: Automação de Luz (NORMAL, REATIVA)
    // Controla iluminação baseado em presença e horário
    create_task("Light Automation", task_light_automation, 
                TASK_PRIORITY_NORMAL, false, 0);
    
    // Tarefa 5: Logger (ALTA, REATIVA)
    // Processa e grava mensagens de log
    create_task("Logger Task", task_logger, 
                TASK_PRIORITY_HIGH, false, 0);
    
    // Tarefa 6: Escalonador (ALTA, PERIÓDICA)
    // Gerencia execução das tarefas
    create_task("Task Scheduler", task_scheduler, 
                TASK_PRIORITY_HIGH, true, 1000);
}

void set_task_enabled(Task* task, bool enabled) {
    if (!task) {
        return;
    }

    if (task->enabled == enabled) {
        return;
    }

    task->enabled = enabled;

    if (g_shared_state) {
        g_shared_state->total_events++;
    }

    if (enabled) {
        log_message(LOG_SYSTEM, "Tarefa '%s' reativada manualmente", task->name);
    } else {
        log_message(LOG_SYSTEM, "Tarefa '%s' pausada manualmente", task->name);
    }
}

void cleanup_tasks(void) {
    // Aguarda todas as tarefas terminarem
    for (int i = 0; i < g_task_count; i++) {
        if (g_tasks[i].state != TASK_STATE_TERMINATED) {
            pthread_join(g_tasks[i].thread_id, NULL);
            g_tasks[i].state = TASK_STATE_TERMINATED;
        }
    }
}

// ==================== IMPLEMENTAÇÃO DAS TAREFAS ====================

// TAREFA 1: Monitor de Segurança (PERIÓDICA, CRÍTICA)
void* task_security_monitor(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_RUNNING;
        
        // Simula leitura de sensores
        if (g_shared_state->security.mode == SECURITY_ARMED) {
            // Simula detecção de movimento (aleatório)
            if (random_int(0, 100) < 5) { // 5% de chance
                if (!g_shared_state->security.motion_detected) {
                    g_shared_state->security.motion_detected = true;
                    send_message(3, "ALERTA: Movimento detectado!");
                    log_message(LOG_SECURITY, "Movimento detectado enquanto sistema armado");
                }
            }
            
            // Simula abertura de porta/janela (aleatório)
            if (random_int(0, 100) < 3) { // 3% de chance
                if (!g_shared_state->security.front_door.is_open) {
                    g_shared_state->security.front_door.is_open = true;
                    g_shared_state->security.front_door.last_change = time(NULL);
                    g_shared_state->security.alarm_active = true;
                    g_shared_state->security.mode = SECURITY_ALARM;
                    send_message(3, "ALARME: Porta frontal aberta!");
                    log_message(LOG_SECURITY, "ALARME DISPARADO: Porta frontal aberta");
                }
            }
        } else {
            // Se desarmado, reseta detecção
            if (g_shared_state->security.motion_detected) {
                g_shared_state->security.motion_detected = false;
            }
        }
        
        // Se alarme está ativo por muito tempo, desativa automaticamente
        if (g_shared_state->security.alarm_active) {
            static time_t alarm_start = 0;
            if (alarm_start == 0) {
                alarm_start = time(NULL);
            }
            
            if (difftime(time(NULL), alarm_start) > g_config.alarm_timeout) {
                g_shared_state->security.alarm_active = false;
                g_shared_state->security.mode = SECURITY_DISARMED;
                alarm_start = 0;
                log_message(LOG_SECURITY, "Alarme desativado automaticamente após timeout");
            }
        }
        
        task->last_execution = time(NULL);
        task->state = TASK_STATE_BLOCKED;
        
        // Aguarda próximo ciclo (escalonamento cooperativo)
        msleep(task->period_ms);
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

// TAREFA 2: Controle de Clima (PERIÓDICA, NORMAL)
void* task_climate_control(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_RUNNING;
        
        // Simula variação de temperatura
        float temp_variation = random_float(-0.5f, 0.5f);
        g_shared_state->climate.current_temperature += temp_variation;

        int open_points = 0;
        if (g_shared_state->security.front_door.is_open) open_points++;
        if (g_shared_state->security.back_door.is_open) open_points++;
        if (g_shared_state->security.window.is_open) open_points++;

        if (open_points > 0) {
            float outside_temp = 30.0f;
            float leak_delta = (outside_temp - g_shared_state->climate.current_temperature) *
                               0.05f * open_points;
            g_shared_state->climate.current_temperature += leak_delta;
        }

        g_shared_state->climate.current_temperature =
            clampf(g_shared_state->climate.current_temperature, 10.0f, 35.0f);

        float temp_diff = g_shared_state->climate.target_temperature -
                          g_shared_state->climate.current_temperature;

        time_t now = time(NULL);
        bool override_active = false;
        if (g_shared_state->climate.manual_override) {
            if (difftime(g_shared_state->climate.manual_override_until, now) <= 0) {
                g_shared_state->climate.manual_override = false;
            } else {
                override_active = true;
            }
        }

        if (override_active) {
            if (g_shared_state->climate.hvac_active) {
                float adjustment = (temp_diff > 0) ? 0.2f : -0.2f;
                g_shared_state->climate.current_temperature += adjustment;
            }
        } else {
            if (fabs(temp_diff) > 2.0f) {
                if (!g_shared_state->climate.hvac_active) {
                    g_shared_state->climate.hvac_active = true;
                    g_shared_state->climate.fan_speed = (fabs(temp_diff) > 5.0f) ? 3 : 2;
                    log_message(LOG_INFO, "HVAC ativado - Temperatura: %.1f°C, Alvo: %.1f°C",
                               g_shared_state->climate.current_temperature,
                               g_shared_state->climate.target_temperature);
                }

                if (g_shared_state->climate.hvac_active) {
                    float adjustment = (temp_diff > 0) ? 0.3f : -0.3f;
                    g_shared_state->climate.current_temperature += adjustment;
                }
            } else {
                if (g_shared_state->climate.hvac_active) {
                    g_shared_state->climate.hvac_active = false;
                    g_shared_state->climate.fan_speed = 0;
                    log_message(LOG_INFO, "HVAC desativado - Temperatura estabilizada");
                }
            }
        }

        task->last_execution = time(NULL);
        task->state = TASK_STATE_BLOCKED;

        msleep(task->period_ms);
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

// TAREFA 3: Gerenciador de Energia (PERIÓDICA, ALTA)
void* task_energy_manager(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_RUNNING;
        
        // Calcula consumo total baseado nos dispositivos ativos
        int base_load = g_shared_state->energy.base_load > 0 ? g_shared_state->energy.base_load : 120;
        if (!g_shared_state->energy.grid_connected) {
            base_load += 40; // equipamentos extras de backup
        }

        int lighting = 0;
        for (int i = 0; i < MAX_ROOMS; i++) {
            if (g_shared_state->lights[i].is_on) {
                int brightness = clamp(g_shared_state->lights[i].brightness, 0, 100);
                int factor = g_shared_state->energy.energy_saving_mode ? 4 : 6;
                lighting += 10 + (brightness * factor) / 10;
            }
        }

        int climate = 0;
        if (g_shared_state->climate.hvac_active) {
            float temp_diff = fabsf(g_shared_state->climate.target_temperature -
                                     g_shared_state->climate.current_temperature);
            climate = 520 + (g_shared_state->climate.fan_speed * 120) + (int)(temp_diff * 35.0f);

            int leak_points = 0;
            if (g_shared_state->security.front_door.is_open) leak_points++;
            if (g_shared_state->security.back_door.is_open) leak_points++;
            if (g_shared_state->security.window.is_open) leak_points++;
            climate += leak_points * 80;

            if (g_shared_state->energy.energy_saving_mode) {
                climate = (int)(climate * 0.85f);
            }
        }

        int security = 25; // sensores e câmeras base
        if (g_shared_state->security.mode == SECURITY_ARMED) {
            security += 35;
        }
        if (g_shared_state->security.motion_detected) {
            security += 10;
        }
        if (g_shared_state->security.alarm_active) {
            security += 140;
        }
        if (g_shared_state->security.front_door.is_open) security += 25;
        if (g_shared_state->security.back_door.is_open) security += 20;
        if (g_shared_state->security.window.is_open) security += 15;

        int auxiliary = g_shared_state->energy.manual_load;
        if (auxiliary < 0) {
            auxiliary = 0;
        }

        int consumption = base_load + lighting + climate + security + auxiliary;

        g_shared_state->energy.base_load = base_load;
        g_shared_state->energy.lighting_consumption = lighting;
        g_shared_state->energy.climate_consumption = climate;
        g_shared_state->energy.security_consumption = security;
        g_shared_state->energy.auxiliary_consumption = auxiliary;
        g_shared_state->energy.total_consumption = consumption;
        
        // Simula geração solar (baseado na hora do dia)
        time_t now = time(NULL);
        struct tm* tm_info = localtime(&now);
        int hour = tm_info->tm_hour;
        
        if (hour >= 6 && hour <= 18) {
            // Dia: gera energia solar
            g_shared_state->energy.solar_generation = random_int(200, 850);

            // Carrega bateria se gerando mais que consumindo
            if (g_shared_state->energy.solar_generation > consumption) {
                if (g_shared_state->energy.battery_level < 100) {
                    g_shared_state->energy.battery_level++;
                }
            } else if (!g_shared_state->energy.grid_connected &&
                       g_shared_state->energy.battery_level > 0) {
                g_shared_state->energy.battery_level--;
            }
        } else {
            // Noite: geração solar baixa
            g_shared_state->energy.solar_generation = random_int(0, 60);

            if (g_shared_state->energy.grid_connected) {
                if (g_shared_state->energy.battery_level < 95 && consumption < 400) {
                    g_shared_state->energy.battery_level++;
                }
            } else if (g_shared_state->energy.battery_level > 0) {
                int drain = clamp((consumption - g_shared_state->energy.solar_generation) / 80, 1, 5);
                g_shared_state->energy.battery_level =
                    clamp(g_shared_state->energy.battery_level - drain, 0, 100);
            }
        }

        if (!g_shared_state->energy.grid_connected &&
            g_shared_state->energy.battery_level == 0) {
            log_message(LOG_WARNING,
                       "Bateria esgotada durante operação fora da rede. Reduza consumo imediato!");
        }

        // Alerta de consumo excessivo
        if (consumption > g_config.max_energy_usage) {
            log_message(LOG_WARNING, "Consumo de energia acima do limite: %dW", consumption);
        }

        // Alerta de bateria baixa
        if (g_shared_state->energy.battery_level < 20) {
            static time_t last_alert = 0;
            if (difftime(time(NULL), last_alert) > 60) {
                log_message(LOG_WARNING, "Nível de bateria baixo: %d%%", 
                           g_shared_state->energy.battery_level);
                last_alert = time(NULL);
            }
        }
        
        task->last_execution = time(NULL);
        task->state = TASK_STATE_BLOCKED;
        
        msleep(task->period_ms);
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

// TAREFA 4: Automação de Luz (REATIVA, NORMAL)
void* task_light_automation(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_BLOCKED;
        
        // Aguarda mensagens de eventos
        Message msg;
        if (receive_message(&msg, 1000)) {
            task->state = TASK_STATE_RUNNING;
            
            // Processa comandos de luz
            if (msg.type == 1) { // Comando de luz
                // Formato: "LIGHT:<room>:<on/off>"
                // Exemplo: "LIGHT:0:1" ou "LIGHT:ALL:0"
                log_message(LOG_INFO, "Processando comando de luz: %s", msg.data);
            }
            
            task->last_execution = time(NULL);
        }
        
        // Lógica de automação baseada em horário
        time_t now = time(NULL);
        struct tm* tm_info = localtime(&now);
        int hour = tm_info->tm_hour;
        
        // Acende luzes automaticamente à noite (18h-6h)
        static bool night_lights_on = false;
        if (hour >= 18 || hour < 6) {
            if (!night_lights_on) {
                g_shared_state->lights[ROOM_LIVING].is_on = true;
                g_shared_state->lights[ROOM_LIVING].brightness = 70;
                night_lights_on = true;
                log_message(LOG_INFO, "Luzes noturnas automáticas ativadas");
            }
        } else {
            if (night_lights_on) {
                night_lights_on = false;
            }
        }
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

// TAREFA 5: Logger (REATIVA, ALTA)
void* task_logger(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_BLOCKED;
        
        // Aguarda mensagens de log
        Message msg;
        if (receive_message(&msg, 500)) {
            task->state = TASK_STATE_RUNNING;
            
            if (msg.type == 2) { // Mensagem de log
                log_to_file(msg.data);
                g_shared_state->total_events++;
            }
            
            task->last_execution = time(NULL);
        }
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

// TAREFA 6: Escalonador (PERIÓDICA, ALTA)
void* task_scheduler(void* arg) {
    Task* task = (Task*)arg;
    
    while (g_shared_state && g_shared_state->system_running) {
        if (!task->enabled) {
            task->state = TASK_STATE_IDLE;
            if (!wait_with_interruption(200)) {
                break;
            }
            continue;
        }

        task->state = TASK_STATE_RUNNING;
        
        // Verifica estado de todas as tarefas
        int running = 0, blocked = 0, idle = 0;
        
        for (int i = 0; i < g_task_count; i++) {
            switch (g_tasks[i].state) {
                case TASK_STATE_RUNNING: running++; break;
                case TASK_STATE_BLOCKED: blocked++; break;
                case TASK_STATE_IDLE: idle++; break;
                default: break;
            }
        }
        
        // Log periódico do estado do escalonador
        static int log_counter = 0;
        if (++log_counter >= 30) { // A cada 30 segundos
            log_message(LOG_SYSTEM, "Escalonador: %d tarefas (Running: %d, Blocked: %d, Idle: %d)",
                       g_task_count, running, blocked, idle);
            log_counter = 0;
        }
        
        task->last_execution = time(NULL);
        task->state = TASK_STATE_BLOCKED;
        
        msleep(task->period_ms);
    }
    
    task->state = TASK_STATE_TERMINATED;
    return NULL;
}

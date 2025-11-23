#include "smarthome_os.h"

// ==================== GERENCIAMENTO DE CONFIGURAÇÃO ====================

void create_default_config(void) {
    FILE* file = fopen(CONFIG_FILE, "w");
    if (!file) {
        perror("Erro ao criar arquivo de configuração");
        return;
    }
    
    fprintf(file, "# ========================================================================\n");
    fprintf(file, "#                  SMART HOME OS - Arquivo de Configuração\n");
    fprintf(file, "# ========================================================================\n");
    fprintf(file, "#\n");
    fprintf(file, "# Este arquivo contém as configurações do sistema de automação residencial.\n");
    fprintf(file, "# Modifique os valores abaixo conforme necessário.\n");
    fprintf(file, "#\n");
    fprintf(file, "# Formato: PARAMETRO=VALOR\n");
    fprintf(file, "# Linhas começando com '#' são comentários e serão ignoradas.\n");
    fprintf(file, "#\n");
    fprintf(file, "# ========================================================================\n\n");
    
    fprintf(file, "# Intervalo de verificação de sensores de segurança (milissegundos)\n");
    fprintf(file, "# Valores menores = verificação mais frequente, mas maior consumo de CPU\n");
    fprintf(file, "# Recomendado: 1000-5000ms\n");
    fprintf(file, "SENSOR_CHECK_INTERVAL=2000\n\n");
    
    fprintf(file, "# Intervalo de verificação de segurança (milissegundos)\n");
    fprintf(file, "# Controla com que frequência o sistema verifica por ameaças\n");
    fprintf(file, "# Recomendado: 1000-3000ms\n");
    fprintf(file, "SECURITY_CHECK_INTERVAL=1500\n\n");
    
    fprintf(file, "# Timeout para apagar luzes automaticamente (segundos)\n");
    fprintf(file, "# Tempo após detectar ausência de movimento para apagar luzes\n");
    fprintf(file, "# 0 = desabilitar automação\n");
    fprintf(file, "AUTO_LIGHT_TIMEOUT=300\n\n");
    
    fprintf(file, "# Tempo de duração do alarme antes de desligar automaticamente (segundos)\n");
    fprintf(file, "# Previne que o alarme fique ativo indefinidamente\n");
    fprintf(file, "# Recomendado: 60-300 segundos\n");
    fprintf(file, "ALARM_TIMEOUT=120\n\n");
    
    fprintf(file, "# Temperatura alvo para o sistema de climatização (graus Celsius)\n");
    fprintf(file, "# O HVAC tentará manter a temperatura próxima a este valor\n");
    fprintf(file, "# Recomendado: 20-24°C\n");
    fprintf(file, "TARGET_TEMPERATURE=22.0\n\n");
    
    fprintf(file, "# Uso máximo de energia permitido (Watts)\n");
    fprintf(file, "# O sistema emitirá alertas se o consumo ultrapassar este valor\n");
    fprintf(file, "# 0 = sem limite\n");
    fprintf(file, "MAX_ENERGY_USAGE=3000\n\n");
    
    fprintf(file, "# ========================================================================\n");
    fprintf(file, "# Fim do arquivo de configuração\n");
    fprintf(file, "# ========================================================================\n");
    
    fclose(file);
    printf("Arquivo de configuração criado: %s\n", CONFIG_FILE);
}

bool load_config(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        return false;
    }
    
    // Valores padrão
    g_config.sensor_check_interval = 2000;
    g_config.security_check_interval = 1500;
    g_config.auto_light_timeout = 300;
    g_config.alarm_timeout = 120;
    g_config.target_temperature = 22.0f;
    g_config.max_energy_usage = 3000;
    
    char line[256];
    int line_number = 0;
    
    while (fgets(line, sizeof(line), file)) {
        line_number++;
        
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        
        // Ignora linhas vazias e comentários
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        
        // Parse do formato PARAMETRO=VALOR
        char* equals = strchr(line, '=');
        if (!equals) {
            fprintf(stderr, "Aviso: linha %d mal formatada: %s\n", line_number, line);
            continue;
        }
        
        *equals = '\0';
        char* param = line;
        char* value = equals + 1;
        
        // Remove espaços em branco
        while (*param == ' ' || *param == '\t') param++;
        while (*value == ' ' || *value == '\t') value++;
        
        // Processa parâmetros
        if (strcmp(param, "SENSOR_CHECK_INTERVAL") == 0) {
            g_config.sensor_check_interval = atoi(value);
            if (g_config.sensor_check_interval < 100) {
                g_config.sensor_check_interval = 100;
            }
        }
        else if (strcmp(param, "SECURITY_CHECK_INTERVAL") == 0) {
            g_config.security_check_interval = atoi(value);
            if (g_config.security_check_interval < 100) {
                g_config.security_check_interval = 100;
            }
        }
        else if (strcmp(param, "AUTO_LIGHT_TIMEOUT") == 0) {
            g_config.auto_light_timeout = atoi(value);
        }
        else if (strcmp(param, "ALARM_TIMEOUT") == 0) {
            g_config.alarm_timeout = atoi(value);
            if (g_config.alarm_timeout < 10) {
                g_config.alarm_timeout = 10;
            }
        }
        else if (strcmp(param, "TARGET_TEMPERATURE") == 0) {
            g_config.target_temperature = atof(value);
            if (g_config.target_temperature < 10.0f) {
                g_config.target_temperature = 10.0f;
            }
            if (g_config.target_temperature > 35.0f) {
                g_config.target_temperature = 35.0f;
            }
        }
        else if (strcmp(param, "MAX_ENERGY_USAGE") == 0) {
            g_config.max_energy_usage = atoi(value);
        }
        else {
            fprintf(stderr, "Aviso: parâmetro desconhecido na linha %d: %s\n", 
                    line_number, param);
        }
    }
    
    fclose(file);
    return true;
}

void print_config(void) {
    printf("\n");
    print_colored(COLOR_CYAN, "╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                        CONFIGURAÇÕES DO SISTEMA                          ║\n");
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    print_colored(COLOR_WHITE, "  Intervalo de Sensores:    ");
    print_colored(COLOR_GREEN, "%d ms\n", g_config.sensor_check_interval);
    
    print_colored(COLOR_WHITE, "  Intervalo de Segurança:   ");
    print_colored(COLOR_GREEN, "%d ms\n", g_config.security_check_interval);
    
    print_colored(COLOR_WHITE, "  Timeout de Luz:           ");
    print_colored(COLOR_GREEN, "%d segundos\n", g_config.auto_light_timeout);
    
    print_colored(COLOR_WHITE, "  Timeout de Alarme:        ");
    print_colored(COLOR_GREEN, "%d segundos\n", g_config.alarm_timeout);
    
    print_colored(COLOR_WHITE, "  Temperatura Alvo:         ");
    print_colored(COLOR_GREEN, "%.1f°C\n", g_config.target_temperature);
    
    print_colored(COLOR_WHITE, "  Uso Máximo de Energia:    ");
    print_colored(COLOR_GREEN, "%d W\n", g_config.max_energy_usage);
    
    printf("\n");
}

bool save_config(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        return false;
    }
    
    fprintf(file, "# ========================================================================\n");
    fprintf(file, "#                  SMART HOME OS - Arquivo de Configuração\n");
    fprintf(file, "# ========================================================================\n\n");
    
    fprintf(file, "SENSOR_CHECK_INTERVAL=%d\n", g_config.sensor_check_interval);
    fprintf(file, "SECURITY_CHECK_INTERVAL=%d\n", g_config.security_check_interval);
    fprintf(file, "AUTO_LIGHT_TIMEOUT=%d\n", g_config.auto_light_timeout);
    fprintf(file, "ALARM_TIMEOUT=%d\n", g_config.alarm_timeout);
    fprintf(file, "TARGET_TEMPERATURE=%.1f\n", g_config.target_temperature);
    fprintf(file, "MAX_ENERGY_USAGE=%d\n", g_config.max_energy_usage);
    
    fclose(file);
    return true;
}

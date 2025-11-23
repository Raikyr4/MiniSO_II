#include "smarthome_os.h"
#include <stdarg.h>

// ==================== SISTEMA DE LOG ====================

static FILE* g_log_file = NULL;

void init_logger(void) {
    g_log_file = fopen(LOG_FILE, "a");
    if (!g_log_file) {
        perror("Erro ao abrir arquivo de log");
        exit(1);
    }
    
    // Escreve cabeçalho do log
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));
    
    fprintf(g_log_file, "\n");
    fprintf(g_log_file, "================================================================================\n");
    fprintf(g_log_file, "  SMART HOME OS - Sistema iniciado em %s\n", timestamp);
    fprintf(g_log_file, "================================================================================\n");
    fflush(g_log_file);
}

void cleanup_logger(void) {
    if (g_log_file) {
        char timestamp[64];
        get_timestamp(timestamp, sizeof(timestamp));
        
        fprintf(g_log_file, "\n");
        fprintf(g_log_file, "================================================================================\n");
        fprintf(g_log_file, "  Sistema encerrado em %s\n", timestamp);
        fprintf(g_log_file, "================================================================================\n\n");
        fflush(g_log_file);
        fclose(g_log_file);
        g_log_file = NULL;
    }
}

const char* get_log_level_string(LogLevel level) {
    switch (level) {
        case LOG_INFO:     return "INFO    ";
        case LOG_WARNING:  return "WARNING ";
        case LOG_ERROR:    return "ERROR   ";
        case LOG_SECURITY: return "SECURITY";
        case LOG_SYSTEM:   return "SYSTEM  ";
        default:           return "UNKNOWN ";
    }
}

const char* get_log_level_color(LogLevel level) {
    switch (level) {
        case LOG_INFO:     return COLOR_GREEN;
        case LOG_WARNING:  return COLOR_YELLOW;
        case LOG_ERROR:    return COLOR_RED;
        case LOG_SECURITY: return COLOR_MAGENTA;
        case LOG_SYSTEM:   return COLOR_CYAN;
        default:           return COLOR_WHITE;
    }
}

void log_message(LogLevel level, const char* format, ...) {
    char message[MAX_LOG_SIZE];
    char timestamp[64];
    
    // Formata a mensagem com argumentos variáveis
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    
    // Obtém timestamp
    get_timestamp(timestamp, sizeof(timestamp));
    
    // Formata linha completa do log
    char log_line[512];
    snprintf(log_line, sizeof(log_line), "[%s] [%s] %s", 
             timestamp, get_log_level_string(level), message);
    
    // Seção crítica: escreve no arquivo de log
    pthread_mutex_lock(&g_log_mutex);
    
    if (g_log_file) {
        fprintf(g_log_file, "%s\n", log_line);
        fflush(g_log_file);
    }
    
    pthread_mutex_unlock(&g_log_mutex);
    
    // Envia para a tarefa de logger via IPC (se não for mensagem da própria tarefa)
    static bool recursive_call = false;
    if (!recursive_call && g_shared_state && g_shared_state->system_running) {
        recursive_call = true;
        send_message(2, log_line);
        recursive_call = false;
    }
}

void log_to_file(const char* message) {
    pthread_mutex_lock(&g_log_mutex);
    
    if (g_log_file) {
        fprintf(g_log_file, "%s\n", message);
        fflush(g_log_file);
    }
    
    pthread_mutex_unlock(&g_log_mutex);
}

void log_system_event(const char* event) {
    log_message(LOG_SYSTEM, "%s", event);
}

void log_security_event(const char* event) {
    log_message(LOG_SECURITY, "%s", event);
}

void log_error(const char* error) {
    log_message(LOG_ERROR, "%s", error);
}

void log_warning(const char* warning) {
    log_message(LOG_WARNING, "%s", warning);
}

void log_info(const char* info) {
    log_message(LOG_INFO, "%s", info);
}

// Função para ler e exibir os últimos logs
void display_recent_logs(int count) {
    FILE* file = fopen(LOG_FILE, "r");
    if (!file) {
        print_colored(COLOR_RED, "Erro ao abrir arquivo de log\n");
        return;
    }
    
    // Conta o número total de linhas
    int total_lines = 0;
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), file)) {
        total_lines++;
    }
    
    // Volta ao início do arquivo
    rewind(file);
    
    // Pula linhas até chegar às últimas 'count'
    int skip_lines = (total_lines > count) ? (total_lines - count) : 0;
    for (int i = 0; i < skip_lines; i++) {
        fgets(buffer, sizeof(buffer), file);
    }
    
    // Exibe as últimas linhas
    print_colored(COLOR_CYAN, "\n╔══════════════════════════════════════════════════════════════════════════╗\n");
    print_colored(COLOR_CYAN, "║                            ÚLTIMOS %2d LOGS                               ║\n", count);
    print_colored(COLOR_CYAN, "╚══════════════════════════════════════════════════════════════════════════╝\n\n");
    
    while (fgets(buffer, sizeof(buffer), file)) {
        // Remove newline
        buffer[strcspn(buffer, "\n")] = 0;
        
        // Coloriza baseado no nível
        if (strstr(buffer, "ERROR")) {
            print_colored(COLOR_RED, "%s\n", buffer);
        } else if (strstr(buffer, "WARNING")) {
            print_colored(COLOR_YELLOW, "%s\n", buffer);
        } else if (strstr(buffer, "SECURITY")) {
            print_colored(COLOR_MAGENTA, "%s\n", buffer);
        } else if (strstr(buffer, "SYSTEM")) {
            print_colored(COLOR_CYAN, "%s\n", buffer);
        } else {
            print_colored(COLOR_GREEN, "%s\n", buffer);
        }
    }
    
    fclose(file);
    printf("\n");
}

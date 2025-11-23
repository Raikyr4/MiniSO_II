#include "smarthome_os.h"

// ==================== FUNÇÕES AUXILIARES ====================

void get_timestamp(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

unsigned long get_uptime(void) {
    if (!g_shared_state) return 0;
    return g_shared_state->uptime_seconds;
}

void msleep(int milliseconds) {
    usleep(milliseconds * 1000);
}

float random_float(float min, float max) {
    float scale = rand() / (float)RAND_MAX;
    return min + scale * (max - min);
}

int random_int(int min, int max) {
    return min + rand() % (max - min + 1);
}

// Função para formatar tempo em formato legível
void format_time(unsigned long seconds, char* buffer, size_t size) {
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;
    
    snprintf(buffer, size, "%02d:%02d:%02d", hours, minutes, secs);
}

// Função para obter hora atual (0-23)
int get_current_hour(void) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    return tm_info->tm_hour;
}

// Função para obter minuto atual (0-59)
int get_current_minute(void) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    return tm_info->tm_min;
}

// Função para obter dia da semana (0=Domingo, 6=Sábado)
int get_day_of_week(void) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    return tm_info->tm_wday;
}

// Converte bytes para formato legível (KB, MB, GB)
void format_bytes(unsigned long bytes, char* buffer, size_t size) {
    if (bytes < 1024) {
        snprintf(buffer, size, "%lu B", bytes);
    } else if (bytes < 1024 * 1024) {
        snprintf(buffer, size, "%.2f KB", bytes / 1024.0);
    } else if (bytes < 1024 * 1024 * 1024) {
        snprintf(buffer, size, "%.2f MB", bytes / (1024.0 * 1024.0));
    } else {
        snprintf(buffer, size, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    }
}

// Função para validar intervalo de valores
bool validate_range(int value, int min, int max) {
    return (value >= min && value <= max);
}

// Função para limitar valor dentro de um intervalo
int clamp(int value, int min, int max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

float clampf(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

// Função para calcular porcentagem
int calculate_percentage(int value, int max) {
    if (max == 0) return 0;
    return (value * 100) / max;
}

// Função para aguardar um período com possibilidade de interrupção
bool wait_with_interruption(int milliseconds) {
    int elapsed = 0;
    int step = 100; // Verifica a cada 100ms
    
    while (elapsed < milliseconds) {
        if (!g_shared_state || !g_shared_state->system_running || g_shutdown_requested) {
            return false; // Interrompido
        }
        
        int remaining = milliseconds - elapsed;
        int sleep_time = (remaining < step) ? remaining : step;
        
        msleep(sleep_time);
        elapsed += sleep_time;
    }
    
    return true; // Completou sem interrupção
}

// Função para gerar um ID único baseado em timestamp
unsigned long generate_unique_id(void) {
    static unsigned long counter = 0;
    return (unsigned long)time(NULL) * 1000 + (counter++ % 1000);
}

// Função para verificar se é dia ou noite
bool is_daytime(void) {
    int hour = get_current_hour();
    return (hour >= 6 && hour < 18);
}

// Função para obter string do dia da semana
const char* get_day_name(int day) {
    static const char* days[] = {
        "Domingo", "Segunda", "Terça", "Quarta", 
        "Quinta", "Sexta", "Sábado"
    };
    
    if (day < 0 || day > 6) return "Inválido";
    return days[day];
}

// Função para obter string do mês
const char* get_month_name(int month) {
    static const char* months[] = {
        "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
        "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
    };
    
    if (month < 0 || month > 11) return "Inválido";
    return months[month];
}

// Função para obter data completa formatada
void get_full_date(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    
    snprintf(buffer, size, "%s, %02d de %s de %04d",
             get_day_name(tm_info->tm_wday),
             tm_info->tm_mday,
             get_month_name(tm_info->tm_mon),
             tm_info->tm_year + 1900);
}

// Função para calcular diferença de tempo em segundos
long time_diff_seconds(time_t start, time_t end) {
    return (long)difftime(end, start);
}

// Função para verificar se um arquivo existe
bool file_exists(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

// Função para obter tamanho de arquivo
long get_file_size(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return -1;
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fclose(file);
    
    return size;
}

// Função para truncar string se muito longa
void truncate_string(char* str, size_t max_length) {
    if (strlen(str) > max_length) {
        str[max_length - 3] = '.';
        str[max_length - 2] = '.';
        str[max_length - 1] = '.';
        str[max_length] = '\0';
    }
}

// Função para converter string para minúsculas
void to_lowercase(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

// Função para converter string para maiúsculas
void to_uppercase(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}

// Função para remover espaços em branco no início e fim
void trim(char* str) {
    if (!str) return;
    
    // Remove do início
    char* start = str;
    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r') {
        start++;
    }
    
    // Remove do fim
    char* end = start + strlen(start) - 1;
    while (end > start && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        end--;
    }
    
    // Copia resultado
    size_t len = end - start + 1;
    memmove(str, start, len);
    str[len] = '\0';
}

// Inicializa gerador de números aleatórios
void init_random(void) {
    srand(time(NULL));
}

#ifndef SMARTHOME_OS_H
#define SMARTHOME_OS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdbool.h>
#include <errno.h>
#include <math.h>
#include <ctype.h>

// ==================== CONSTANTES E DEFINIÇÕES ====================

#define MAX_TASKS 10
#define MAX_LOG_SIZE 256
#define CONFIG_FILE "config.txt"
#define LOG_FILE "log.txt"
#define USERS_FILE "users.txt"
#define SHM_KEY 1234
#define MAX_USERS 16

// Cores ANSI para interface bonita
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_YELLOW  "\033[1;33m"
#define COLOR_BLUE    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CYAN    "\033[1;36m"
#define COLOR_WHITE   "\033[1;37m"
#define COLOR_GRAY    "\033[0;37m"
#define BG_BLACK      "\033[40m"
#define BG_RED        "\033[41m"
#define BG_GREEN      "\033[42m"
#define BG_YELLOW     "\033[43m"
#define BG_BLUE       "\033[44m"

// Símbolos Unicode para melhor visualização
#define SYMBOL_CHECK  "✓"
#define SYMBOL_CROSS  "✗"
#define SYMBOL_WARN   "⚠"
#define SYMBOL_INFO   "ℹ"
#define SYMBOL_FIRE   "🔥"
#define SYMBOL_LIGHT  "💡"
#define SYMBOL_LOCK   "🔒"
#define SYMBOL_UNLOCK "🔓"
#define SYMBOL_TEMP   "🌡"
#define SYMBOL_ENERGY "⚡"

// ==================== ENUMERAÇÕES ====================

typedef enum {
    TASK_PRIORITY_LOW = 0,
    TASK_PRIORITY_NORMAL = 1,
    TASK_PRIORITY_HIGH = 2,
    TASK_PRIORITY_CRITICAL = 3
} TaskPriority;

typedef enum {
    TASK_STATE_IDLE = 0,
    TASK_STATE_RUNNING = 1,
    TASK_STATE_BLOCKED = 2,
    TASK_STATE_TERMINATED = 3
} TaskState;

typedef enum {
    SECURITY_DISARMED = 0,
    SECURITY_ARMED = 1,
    SECURITY_ALARM = 2
} SecurityMode;

typedef enum {
    USER_ROLE_VIEWER = 0,
    USER_ROLE_OPERATOR = 1,
    USER_ROLE_ADMIN = 2
} UserRole;

typedef enum {
    ROOM_LIVING = 0,
    ROOM_KITCHEN = 1,
    ROOM_BEDROOM = 2,
    ROOM_BATHROOM = 3,
    MAX_ROOMS = 4
} RoomType;

typedef enum {
    LOG_INFO = 0,
    LOG_WARNING = 1,
    LOG_ERROR = 2,
    LOG_SECURITY = 3,
    LOG_SYSTEM = 4
} LogLevel;

// ==================== ESTRUTURAS DE DADOS ====================

// Configuração do sistema (lida do arquivo)
typedef struct {
    int sensor_check_interval;      // Intervalo de checagem de sensores (ms)
    int auto_light_timeout;         // Timeout para apagar luzes automáticas (segundos)
    int alarm_timeout;              // Tempo de alarme antes de desligar (segundos)
    float target_temperature;       // Temperatura alvo (°C)
    int max_energy_usage;           // Uso máximo de energia (W)
    int security_check_interval;    // Intervalo de verificação de segurança (ms)
} SystemConfig;

// Estado das luzes de cada cômodo
typedef struct {
    bool is_on;
    int brightness;  // 0-100
    int color_temp;  // Kelvin (2700-6500)
} LightState;

// Estado de um sensor de porta/janela
typedef struct {
    bool is_open;
    time_t last_change;
} DoorSensor;

// Estado de segurança
typedef struct {
    SecurityMode mode;
    bool motion_detected;
    bool alarm_active;
    DoorSensor front_door;
    DoorSensor back_door;
    DoorSensor window;
    int failed_access_attempts;
} SecurityState;

// Estado do clima
typedef struct {
    float current_temperature;
    float target_temperature;
    bool hvac_active;
    int fan_speed;  // 0-3
    bool manual_override;
    time_t manual_override_until;
} ClimateState;

// Estado de energia
typedef struct {
    int total_consumption;  // Watts
    int solar_generation;   // Watts
    bool grid_connected;
    int battery_level;      // 0-100%
    int lighting_consumption;
    int climate_consumption;
    int security_consumption;
    int auxiliary_consumption;
    int base_load;
    bool energy_saving_mode;
    int manual_load;        // Carga adicional simulada
} EnergyState;

// Estado compartilhado do sistema (memória compartilhada)
typedef struct {
    volatile bool system_running;
    volatile bool emergency_shutdown;
    
    SecurityState security;
    ClimateState climate;
    EnergyState energy;
    LightState lights[MAX_ROOMS];
    
    // Estatísticas
    unsigned long uptime_seconds;
    int total_events;
    time_t start_time;
} SharedSystemState;

// Estrutura de uma tarefa
typedef struct {
    pthread_t thread_id;
    char name[32];
    TaskPriority priority;
    TaskState state;
    bool is_periodic;
    int period_ms;  // Para tarefas periódicas
    void* (*function)(void*);
    time_t last_execution;
    volatile bool enabled;
} Task;

// Mensagem para comunicação entre tarefas
typedef struct {
    int type;
    char data[128];
    time_t timestamp;
} Message;

// Fila de mensagens
typedef struct {
    Message messages[100];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
    sem_t items;
    sem_t spaces;
} MessageQueue;

typedef struct {
    char username[32];
    char password[32];
    UserRole role;
} UserAccount;

// ==================== VARIÁVEIS GLOBAIS ====================

extern SystemConfig g_config;
extern SharedSystemState* g_shared_state;
extern int g_shm_id;
extern pthread_mutex_t g_log_mutex;
extern MessageQueue g_message_queue;
extern Task g_tasks[MAX_TASKS];
extern int g_task_count;
extern volatile sig_atomic_t g_shutdown_requested;
extern UserAccount g_users[MAX_USERS];
extern int g_user_count;
extern UserAccount* g_current_user;

// ==================== PROTÓTIPOS DE FUNÇÕES ====================

// tasks.c
void init_tasks(void);
void cleanup_tasks(void);
void* task_security_monitor(void* arg);
void* task_climate_control(void* arg);
void* task_energy_manager(void* arg);
void* task_light_automation(void* arg);
void* task_logger(void* arg);
void* task_scheduler(void* arg);
Task* create_task(const char* name, void* (*function)(void*),
                  TaskPriority priority, bool is_periodic, int period_ms);
void set_task_enabled(Task* task, bool enabled);

// ipc.c
void init_ipc(void);
void cleanup_ipc(void);
void send_message(int type, const char* data);
bool receive_message(Message* msg, int timeout_ms);
void init_message_queue(void);
void cleanup_message_queue(void);

// logger.c
void init_logger(void);
void cleanup_logger(void);
void log_message(LogLevel level, const char* format, ...);
void log_to_file(const char* message);
void display_recent_logs(int count);

// ui.c
void init_ui(void);
void display_banner(void);
void display_main_menu(void);
void display_system_status(void);
void display_security_panel(void);
void display_climate_panel(void);
void display_energy_panel(void);
void display_lights_panel(void);
const char* get_room_name(RoomType room);
void clear_screen(void);
void handle_user_input(void);
void run_automated_demo(void);
void print_colored(const char* color, const char* format, ...);
void print_box(const char* title, int width);
void display_loading_bar(int percentage);

// config.c
bool load_config(const char* filename);
void create_default_config(void);

// auth.c
void init_auth_system(void);
bool load_users_from_file(const char* filename);
void create_default_users(void);
bool verify_credentials(const char* username, const char* password, UserAccount** out_user);
const char* get_role_name(UserRole role);
void set_current_user(UserAccount* user);
void logout_user(void);
bool user_has_min_role(UserRole role);

// ui helpers adicionais
bool prompt_user_login(void);
void handle_lights_control_menu(void);
void handle_task_management_menu(void);
void handle_security_panel_menu(void);
void handle_climate_control_menu(void);
void handle_energy_management_menu(void);
void display_user_info(void);

// utils.c
void get_timestamp(char* buffer, size_t size);
unsigned long get_uptime(void);
void msleep(int milliseconds);
float random_float(float min, float max);
int random_int(int min, int max);
bool file_exists(const char* filename);
int clamp(int value, int min, int max);
float clampf(float value, float min, float max);
bool wait_with_interruption(int milliseconds);

#endif // SMARTHOME_OS_H

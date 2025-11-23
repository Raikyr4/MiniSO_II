#include "smarthome_os.h"

// ==================== COMUNICAÇÃO INTER-PROCESSOS ====================

void init_message_queue(void) {
    g_message_queue.head = 0;
    g_message_queue.tail = 0;
    g_message_queue.count = 0;
    
    // Inicializa mutex
    if (pthread_mutex_init(&g_message_queue.mutex, NULL) != 0) {
        perror("Erro ao inicializar mutex da fila");
        exit(1);
    }
    
    // Inicializa semáforos
    if (sem_init(&g_message_queue.items, 0, 0) != 0) {
        perror("Erro ao inicializar semáforo de itens");
        exit(1);
    }
    
    if (sem_init(&g_message_queue.spaces, 0, 100) != 0) {
        perror("Erro ao inicializar semáforo de espaços");
        exit(1);
    }
    
    log_message(LOG_SYSTEM, "Fila de mensagens inicializada");
}

void cleanup_message_queue(void) {
    pthread_mutex_destroy(&g_message_queue.mutex);
    sem_destroy(&g_message_queue.items);
    sem_destroy(&g_message_queue.spaces);
}

void send_message(int type, const char* data) {
    // Aguarda espaço disponível na fila (produtor)
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 2; // Timeout de 2 segundos
    
    if (sem_timedwait(&g_message_queue.spaces, &ts) != 0) {
        if (errno == ETIMEDOUT) {
            log_message(LOG_WARNING, "Timeout ao enviar mensagem (fila cheia)");
        }
        return;
    }
    
    // Seção crítica: adiciona mensagem à fila
    pthread_mutex_lock(&g_message_queue.mutex);
    
    Message* msg = &g_message_queue.messages[g_message_queue.tail];
    msg->type = type;
    strncpy(msg->data, data, sizeof(msg->data) - 1);
    msg->data[sizeof(msg->data) - 1] = '\0';
    msg->timestamp = time(NULL);
    
    g_message_queue.tail = (g_message_queue.tail + 1) % 100;
    g_message_queue.count++;
    
    pthread_mutex_unlock(&g_message_queue.mutex);
    
    // Sinaliza que há um novo item disponível (consumidor)
    sem_post(&g_message_queue.items);
}

bool receive_message(Message* msg, int timeout_ms) {
    if (!msg) return false;
    
    // Aguarda mensagem disponível (consumidor)
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_ms / 1000;
    ts.tv_nsec += (timeout_ms % 1000) * 1000000;
    
    // Ajusta overflow de nanosegundos
    if (ts.tv_nsec >= 1000000000) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000;
    }
    
    if (sem_timedwait(&g_message_queue.items, &ts) != 0) {
        return false; // Timeout ou erro
    }
    
    // Seção crítica: remove mensagem da fila
    pthread_mutex_lock(&g_message_queue.mutex);
    
    *msg = g_message_queue.messages[g_message_queue.head];
    g_message_queue.head = (g_message_queue.head + 1) % 100;
    g_message_queue.count--;
    
    pthread_mutex_unlock(&g_message_queue.mutex);
    
    // Sinaliza que há um espaço disponível (produtor)
    sem_post(&g_message_queue.spaces);
    
    return true;
}

void init_ipc(void) {
    init_message_queue();
    log_message(LOG_SYSTEM, "Sistema de IPC inicializado com sucesso");
}

void cleanup_ipc(void) {
    cleanup_message_queue();
    log_message(LOG_SYSTEM, "Sistema de IPC finalizado");
}

// ==================== FUNÇÕES AUXILIARES DE IPC ====================

int get_queue_size(void) {
    int size;
    pthread_mutex_lock(&g_message_queue.mutex);
    size = g_message_queue.count;
    pthread_mutex_unlock(&g_message_queue.mutex);
    return size;
}

bool is_queue_empty(void) {
    return get_queue_size() == 0;
}

bool is_queue_full(void) {
    return get_queue_size() >= 100;
}

void clear_message_queue(void) {
    pthread_mutex_lock(&g_message_queue.mutex);
    g_message_queue.head = 0;
    g_message_queue.tail = 0;
    g_message_queue.count = 0;
    pthread_mutex_unlock(&g_message_queue.mutex);
    
    log_message(LOG_SYSTEM, "Fila de mensagens limpa");
}

#include "smarthome_os.h"
#include <strings.h>

// ==================== ESTADO DE AUTENTICAÇÃO ====================

UserAccount g_users[MAX_USERS];
int g_user_count = 0;
UserAccount* g_current_user = NULL;

static UserRole parse_role(const char* role_str) {
    if (!role_str) {
        return USER_ROLE_VIEWER;
    }

    if (strcasecmp(role_str, "admin") == 0) {
        return USER_ROLE_ADMIN;
    }
    if (strcasecmp(role_str, "operator") == 0 || strcasecmp(role_str, "operador") == 0) {
        return USER_ROLE_OPERATOR;
    }
    return USER_ROLE_VIEWER;
}

static const char* role_to_string(UserRole role) {
    switch (role) {
        case USER_ROLE_ADMIN:    return "Administrador";
        case USER_ROLE_OPERATOR: return "Operador";
        default:                 return "Visualizador";
    }
}

static void trim_whitespace(char* str) {
    if (!str) return;

    char* start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    char* end = str + strlen(str);
    while (end > str && isspace((unsigned char)*(end - 1))) {
        end--;
    }

    *end = '\0';
}

void create_default_users(void) {
    FILE* file = fopen(USERS_FILE, "w");
    if (!file) {
        perror("Erro ao criar arquivo de usuários");
        return;
    }

    fprintf(file, "# Usuários do Smart Home OS\n");
    fprintf(file, "# Formato: usuario:senha:perfil\n");
    fprintf(file, "# Perfis disponíveis: viewer, operator, admin\n\n");
    fprintf(file, "admin:admin123:admin\n");
    fprintf(file, "operador:smart123:operator\n");
    fprintf(file, "convidado:guest:viewer\n");

    fclose(file);
}

bool load_users_from_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        return false;
    }

    g_user_count = 0;

    char line[256];
    while (fgets(line, sizeof(line), file) && g_user_count < MAX_USERS) {
        line[strcspn(line, "\n")] = '\0';
        trim_whitespace(line);

        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        char* username = strtok(line, ":");
        char* password = strtok(NULL, ":");
        char* role = strtok(NULL, ":");

        if (!username || !password) {
            continue;
        }

        trim_whitespace(username);
        trim_whitespace(password);
        trim_whitespace(role);

        UserAccount* user = &g_users[g_user_count++];
        strncpy(user->username, username, sizeof(user->username) - 1);
        user->username[sizeof(user->username) - 1] = '\0';
        strncpy(user->password, password, sizeof(user->password) - 1);
        user->password[sizeof(user->password) - 1] = '\0';
        user->role = parse_role(role);
    }

    fclose(file);

    return g_user_count > 0;
}

void init_auth_system(void) {
    if (!file_exists(USERS_FILE)) {
        create_default_users();
    }

    if (!load_users_from_file(USERS_FILE)) {
        create_default_users();
        load_users_from_file(USERS_FILE);
    }

    g_current_user = NULL;

    log_message(LOG_SYSTEM, "Sistema de autenticação carregou %d usuário(s)", g_user_count);
}

const char* get_role_name(UserRole role) {
    return role_to_string(role);
}

bool verify_credentials(const char* username, const char* password, UserAccount** out_user) {
    if (!username || !password) {
        return false;
    }

    for (int i = 0; i < g_user_count; i++) {
        if (strcmp(g_users[i].username, username) == 0 &&
            strcmp(g_users[i].password, password) == 0) {
            if (out_user) {
                *out_user = &g_users[i];
            }
            return true;
        }
    }

    return false;
}

void set_current_user(UserAccount* user) {
    g_current_user = user;
    if (user) {
        log_message(LOG_SECURITY, "Usuário '%s' autenticado com perfil %s",
                    user->username, get_role_name(user->role));
    }
}

void logout_user(void) {
    if (g_current_user) {
        log_message(LOG_SECURITY, "Usuário '%s' realizou logout", g_current_user->username);
    }
    g_current_user = NULL;
}

bool user_has_min_role(UserRole role) {
    return g_current_user && g_current_user->role >= role;
}


/** @file parser.c
 * @brief Implementation of command line parsing
 * @author Habiba Benkemouche
 * @author Loubna El hafi
 * @date 2025-26
 * @details Implémentation des fonctions d'analyse des lignes de commande.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#include "parser.h"
#include "processus.h"


int trim(char* str) {
    if (str == NULL) return -1;

    size_t len = strlen(str);
    size_t start = 0;
    size_t end = len;

    while (start < len && isspace((unsigned char)str[start])) start++;
    while (end > start && isspace((unsigned char)str[end - 1])) end--;

    if (start > 0) memmove(str, str + start, end - start);
    str[end - start] = '\0';
    return 0;
}

int clean(char* str) {
    if (str == NULL) return -1;

    size_t i = 0, j = 0;
    int in_space = 0;

    while (str[i] != '\0') {
        if (str[i] == ' ' || str[i] == '\t') {
            if (!in_space) {
                str[j++] = ' ';
                in_space = 1;
            }
        } else {
            str[j++] = str[i];
            in_space = 0;
        }
        i++;
    }
    str[j] = '\0';
    return 0;
}

int separate_s(char* str, char* s, size_t max) {
    if (str == NULL || s == NULL) return -1;

    char temp[max];
    size_t i = 0, j = 0;

    while (str[i] != '\0' && j < max - 1) {
        if (strchr(s, str[i]) != NULL) {
            if (j > 0 && temp[j - 1] != ' ') {
                if (j >= max - 1) return -1;
                temp[j++] = ' ';
            }
            if (j >= max - 1) return -1;
            temp[j++] = str[i];
            if (j >= max - 1) return -1;
            temp[j++] = ' ';
        } else {
            if (j >= max - 1) return -1;
            temp[j++] = str[i];
        }
        i++;
    }

    if (str[i] != '\0') return -1;
    temp[j] = '\0';

    strncpy(str, temp, max - 1);
    str[max - 1] = '\0';
    return 0;
}

int replace(char* str, const char* s, const char* t, size_t max) {
    if (str == NULL || s == NULL || t == NULL) return -1;

    size_t s_len = strlen(s);
    size_t t_len = strlen(t);
    if (s_len == 0) return 0;

    char temp[max];
    size_t i = 0, j = 0;

    while (str[i] != '\0') {
        if (strncmp(&str[i], s, s_len) == 0) {
            if (j + t_len >= max) return -1;
            memcpy(&temp[j], t, t_len);
            j += t_len;
            i += s_len;
        } else {
            if (j >= max - 1) return -1;
            temp[j++] = str[i++];
        }
    }

    temp[j] = '\0';
    strncpy(str, temp, max - 1);
    str[max - 1] = '\0';
    return 0;
}

int substenv(char* str, size_t max) {
    if (str == NULL) return -1;

    char temp[max];
    size_t i = 0, j = 0;

    while (str[i] != '\0' && j < max - 1) {
        if (str[i] == '$') {
            char var_name[256];
            size_t var_len = 0;

            i++;
            if (str[i] == '{') {
                i++;
                while (str[i] != '\0' && str[i] != '}' && var_len < sizeof(var_name) - 1) {
                    var_name[var_len++] = str[i++];
                }
                if (str[i] == '}') i++;
            } else {
                while (str[i] != '\0' && (isalnum((unsigned char)str[i]) || str[i] == '_')
                       && var_len < sizeof(var_name) - 1) {
                    var_name[var_len++] = str[i++];
                }
            }
            var_name[var_len] = '\0';

            const char* env_value = getenv(var_name);
            if (env_value == NULL) env_value = "";

            size_t env_len = strlen(env_value);
            if (j + env_len >= max) return -1;
            memcpy(&temp[j], env_value, env_len);
            j += env_len;
        } else {
            if (j >= max - 1) return -1;
            temp[j++] = str[i++];
        }
    }

    if (str[i] != '\0') return -1;
    temp[j] = '\0';

    strncpy(str, temp, max - 1);
    str[max - 1] = '\0';
    return 0;
}

int strcut(char* str, char sep, char** tokens, size_t max) {
    if (str == NULL || tokens == NULL) return -1;

    int count = 0;
    char* p = str;

    while (*p != '\0' && count < (int)max - 1) {
        while (*p == sep) {
            *p = '\0';
            p++;
        }
        if (*p == '\0') break;

        tokens[count++] = p;

        while (*p != '\0' && *p != sep) p++;
    }

    tokens[count] = NULL;
    return count;
}


static int normalize_operators(char* dst, size_t dst_max, const char* src) {
    size_t i = 0, j = 0;

    if (!dst || !src || dst_max == 0) return -1;

    #define ADD_CHAR(C) do { \
        if (j + 1 >= dst_max) return -1; \
        dst[j++] = (C); \
    } while(0)

    #define ADD_SPACE() do { \
        if (j > 0 && dst[j - 1] != ' ') ADD_CHAR(' '); \
    } while(0)

    #define ADD_TOKEN(TOK) do { \
        const char* __t = (TOK); \
        size_t __k = 0; \
        ADD_SPACE(); \
        while (__t[__k] != '\0') { ADD_CHAR(__t[__k]); __k++; } \
        ADD_SPACE(); \
    } while(0)

    while (src[i] != '\0') {
        if (src[i] == ' ' || src[i] == '\t' || src[i] == '\n' || src[i] == '\r') {
            ADD_CHAR(' ');
            i++;
            continue;
        }

        if (strncmp(&src[i], "2>&1", 4) == 0) { ADD_TOKEN("2>&1"); i += 4; continue; }
        if (strncmp(&src[i], ">&2", 3) == 0)  { ADD_TOKEN(">&2");  i += 3; continue; }
        if (strncmp(&src[i], "2>>", 3) == 0)  { ADD_TOKEN("2>>");  i += 3; continue; }
        if (strncmp(&src[i], "2>", 2) == 0)   { ADD_TOKEN("2>");   i += 2; continue; }
        if (strncmp(&src[i], ">>", 2) == 0)   { ADD_TOKEN(">>");   i += 2; continue; }
        if (strncmp(&src[i], "&&", 2) == 0)   { ADD_TOKEN("&&");   i += 2; continue; }
        if (strncmp(&src[i], "||", 2) == 0)   { ADD_TOKEN("||");   i += 2; continue; }

        if (src[i] == ';') { ADD_TOKEN(";"); i++; continue; }
        if (src[i] == '|') { ADD_TOKEN("|"); i++; continue; }
        if (src[i] == '<') { ADD_TOKEN("<"); i++; continue; }
        if (src[i] == '>') { ADD_TOKEN(">"); i++; continue; }
        if (src[i] == '&') { ADD_TOKEN("&"); i++; continue; }
        if (src[i] == '!') { ADD_TOKEN("!"); i++; continue; }

        ADD_CHAR(src[i]);
        i++;
    }

    dst[j] = '\0';

    #undef ADD_CHAR
    #undef ADD_SPACE
    #undef ADD_TOKEN

    return 0;
}



int parse_command_line(command_line_t* cmdl, const char* line) {
    if (!cmdl || !line) return -1;

    strncpy(cmdl->command_line, line, MAX_CMD_LINE - 1);
    cmdl->command_line[MAX_CMD_LINE - 1] = '\0';

    if (trim(cmdl->command_line) != 0) return -1;
    if (substenv(cmdl->command_line, MAX_CMD_LINE) != 0) return -1;

    char norm[MAX_CMD_LINE];
    if (normalize_operators(norm, sizeof(norm), cmdl->command_line) != 0) return -1;
    strncpy(cmdl->command_line, norm, MAX_CMD_LINE - 1);
    cmdl->command_line[MAX_CMD_LINE - 1] = '\0';

    (void)separate_s(cmdl->command_line, ";", MAX_CMD_LINE);
    (void)replace(cmdl->command_line, "  ", " ", MAX_CMD_LINE);

    if (clean(cmdl->command_line) != 0) return -1;
    if (trim(cmdl->command_line) != 0) return -1;

    int num_tokens = strcut(cmdl->command_line, ' ', cmdl->tokens, MAX_CMD_LINE / 2 + 1);
    if (num_tokens < 0) return -1;

    int token_index = 0;
    int argv_index = 0;

    processus_t* current_proc = add_processus(cmdl, UNCONDITIONAL);
    if (!current_proc) {
        close_fds(cmdl);
        return -1;
    }

    while (cmdl->tokens[token_index] != NULL) {
        char* token = cmdl->tokens[token_index];

        if (strcmp(token, ";") == 0) {
            if (cmdl->tokens[token_index + 1] == NULL) break;
            current_proc->argv[argv_index] = NULL;
            current_proc = add_processus(cmdl, UNCONDITIONAL);
            if (!current_proc) { close_fds(cmdl); return -1; }
            argv_index = 0;
            token_index++;
            continue;
        }

        if (strcmp(token, "&&") == 0) {
            if (cmdl->tokens[token_index + 1] == NULL) break;
            current_proc->argv[argv_index] = NULL;
            current_proc = add_processus(cmdl, ON_SUCCESS);
            if (!current_proc) { close_fds(cmdl); return -1; }
            argv_index = 0;
            token_index++;
            continue;
        }

        if (strcmp(token, "||") == 0) {
            if (cmdl->tokens[token_index + 1] == NULL) break;
            current_proc->argv[argv_index] = NULL;
            current_proc = add_processus(cmdl, ON_FAILURE);
            if (!current_proc) { close_fds(cmdl); return -1; }
            argv_index = 0;
            token_index++;
            continue;
        }

        if (strcmp(token, "&") == 0) {
            current_proc->is_background = 1;
            current_proc->argv[argv_index] = NULL;

            if (cmdl->tokens[token_index + 1] != NULL) {
                current_proc = add_processus(cmdl, UNCONDITIONAL);
                if (!current_proc) { close_fds(cmdl); return -1; }
                argv_index = 0;
            }
            token_index++;
            continue;
        }

        if (strcmp(token, "!") == 0) {
            current_proc->invert = 1;
            token_index++;
            continue;
        }

        if (strcmp(token, "<") == 0) {
            token_index++;
            if (!cmdl->tokens[token_index]) { fprintf(stderr, "syntax: expected file after <\n"); close_fds(cmdl); return -1; }
            int fd = open(cmdl->tokens[token_index], O_RDONLY);
            if (fd < 0) { perror("open"); close_fds(cmdl); return -1; }
            current_proc->stdin_fd = fd;
            if (add_fd(cmdl, fd) != 0) { close(fd); close_fds(cmdl); return -1; }
            token_index++;
            continue;
        }

        if (strcmp(token, ">") == 0) {
            token_index++;
            if (!cmdl->tokens[token_index]) { fprintf(stderr, "syntax: expected file after >\n"); close_fds(cmdl); return -1; }
            int fd = open(cmdl->tokens[token_index], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { perror("open"); close_fds(cmdl); return -1; }
            current_proc->stdout_fd = fd;
            if (add_fd(cmdl, fd) != 0) { close(fd); close_fds(cmdl); return -1; }
            token_index++;
            continue;
        }

        if (strcmp(token, ">>") == 0) {
            token_index++;
            if (!cmdl->tokens[token_index]) { fprintf(stderr, "syntax: expected file after >>\n"); close_fds(cmdl); return -1; }
            int fd = open(cmdl->tokens[token_index], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) { perror("open"); close_fds(cmdl); return -1; }
            current_proc->stdout_fd = fd;
            if (add_fd(cmdl, fd) != 0) { close(fd); close_fds(cmdl); return -1; }
            token_index++;
            continue;
        }

        if (strcmp(token, "2>") == 0) {
            token_index++;
            if (!cmdl->tokens[token_index]) { fprintf(stderr, "syntax: expected file after 2>\n"); close_fds(cmdl); return -1; }
            int fd = open(cmdl->tokens[token_index], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { perror("open"); close_fds(cmdl); return -1; }
            current_proc->stderr_fd = fd;
            if (add_fd(cmdl, fd) != 0) { close(fd); close_fds(cmdl); return -1; }
            token_index++;
            continue;
        }

        if (strcmp(token, "2>>") == 0) {
            token_index++;
            if (!cmdl->tokens[token_index]) { fprintf(stderr, "syntax: expected file after 2>>\n"); close_fds(cmdl); return -1; }
            int fd = open(cmdl->tokens[token_index], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) { perror("open"); close_fds(cmdl); return -1; }
            current_proc->stderr_fd = fd;
            if (add_fd(cmdl, fd) != 0) { close(fd); close_fds(cmdl); return -1; }
            token_index++;
            continue;
        }

        if (strcmp(token, ">&2") == 0) {
            current_proc->stdout_fd = 2;
            token_index++;
            continue;
        }

        if (strcmp(token, "2>&1") == 0) {
            current_proc->stderr_fd = 1;
            token_index++;
            continue;
        }

        /* pipe */
        if (strcmp(token, "|") == 0) {
            current_proc->argv[argv_index] = NULL;

            int pipefd[2];
            if (pipe(pipefd) < 0) { perror("pipe"); close_fds(cmdl); return -1; }

            current_proc->stdout_fd = pipefd[1];
            if (add_fd(cmdl, pipefd[0]) != 0 || add_fd(cmdl, pipefd[1]) != 0) {
                close(pipefd[0]); close(pipefd[1]);
                close_fds(cmdl);
                return -1;
            }

            processus_t* next_proc = add_processus(cmdl, UNCONDITIONAL);
            if (!next_proc) { close_fds(cmdl); return -1; }

            next_proc->stdin_fd = pipefd[0];

            current_proc = next_proc;
            argv_index = 0;
            token_index++;
            continue;
        }

        if (argv_index >= MAX_ARGS - 1) {
            fprintf(stderr, "too many args (max %d)\n", MAX_ARGS - 1);
            close_fds(cmdl);
            return -1;
        }
        if (argv_index == 0) current_proc->path = token;
        current_proc->argv[argv_index++] = token;

        token_index++;
    }

    if (current_proc) current_proc->argv[argv_index] = NULL;
    return 0;
}

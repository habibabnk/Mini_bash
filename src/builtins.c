/** @file builtins.c
 * @brief Implementation of built-in commands
 * @author Habiba Benkemouche
 * @author Loubna El hafi
 * @date 2025-26
 * @details Implémentation des fonctions des commandes intégrées.
 */

#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

#include "builtins.h"
#include "processus.h"

/** @brief Fonction de vérification si une commande est une commande "built-in".
 * @param cmd Nom de la commande à vérifier.
 * @return int 1 si la commande est intégrée, 0 sinon.
 * @details Les commandes intégrées sont a minima: cd, exit, export, unset, pwd.
 */
int is_builtin(const processus_t* cmd) {
    if (cmd == NULL || cmd->path == NULL) return 0;
    
    const char* command = cmd->path;
    
    if (strcmp(command, "cd") == 0 ||
        strcmp(command, "exit") == 0 ||
        strcmp(command, "export") == 0 ||
        strcmp(command, "unset") == 0 ||
        strcmp(command, "pwd") == 0) {
        return 1;
    }
    
    return 0;
}

/** @brief Fonction d'exécution d'une commande intégrée.
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 */
int exec_builtin(processus_t* cmd) {
    if (cmd == NULL || cmd->path == NULL) return -1;
    
    if (strcmp(cmd->path, "cd") == 0) {
        return builtin_cd(cmd);
    } else if (strcmp(cmd->path, "exit") == 0) {
        return builtin_exit(cmd);
    } else if (strcmp(cmd->path, "export") == 0) {
        return builtin_export(cmd);
    } else if (strcmp(cmd->path, "unset") == 0) {
        return builtin_unset(cmd);
    } else if (strcmp(cmd->path, "pwd") == 0) {
        return builtin_pwd(cmd);
    }
    
    return -1;
}

/** Fonctions spécifiques aux commandes intégrées. */
/** @brief Fonction d'exécution de la commande "cd".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Déplace le CWD du processus vers le répertoire spécifié dans le premier argument de la commande.
 *  Si aucun argument n'est fourni, le CWD est déplacé vers le répertoire HOME de l'utilisateur.
 *  En cas d'erreur (répertoire inexistant, permission refusée, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */
int builtin_cd(processus_t* cmd) {
    if (cmd == NULL) return -1;
    
    const char* path = NULL;
    
    // If no argument, use HOME
    if (cmd->argv[1] == NULL) {
        path = getenv("HOME");
        if (path == NULL) {
            dprintf(cmd->stderr_fd, "cd: HOME not set\n");
            return -1;
        }
    } else {
        path = cmd->argv[1];
    }
    
    if (chdir(path) != 0) {
        dprintf(cmd->stderr_fd, "cd: cannot change directory to %s\n", path);
        return -1;
    }
    
    return 0;
}

/** @brief Fonction d'exécution de la commande "exit".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Termine le shell avec le code de sortie spécifié dans le premier argument de la commande.
 *  Si aucun argument n'est fourni, le shell se termine avec le code de sortie 0.
 *  En cas d'erreur (argument non numérique, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur
 */
int builtin_exit(processus_t* cmd) {
    if (cmd == NULL) return -1;
    
    int exit_code = 0;
    
    if (cmd->argv[1] != NULL) {
        char* endptr;
        long code = strtol(cmd->argv[1], &endptr, 10);
        
        if (*endptr != '\0' || code < 0 || code > 255) {
            dprintf(cmd->stderr_fd, "exit: invalid exit code\n");
            return -1;
        }
        exit_code = (int)code;
    }
    
    exit(exit_code);
}

/** @brief Fonction d'exécution de la commande "export".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Ajoute ou modifie une variable d'environnement dans l'environnement du shell. En cas d'erreur (format invalide, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */
int builtin_export(processus_t* cmd) {
    if (cmd == NULL || cmd->argv[1] == NULL) {
        dprintf(cmd->stderr_fd, "export: missing argument\n");
        return -1;
    }
    
    const char* arg = cmd->argv[1];
    const char* eq = strchr(arg, '=');
    
    if (eq == NULL) {
        dprintf(cmd->stderr_fd, "export: invalid format (expected VAR=value)\n");
        return -1;
    }
    
    // Use setenv to set the environment variable
    size_t var_len = eq - arg;
    char var_name[256];
    
    if (var_len >= sizeof(var_name)) {
        dprintf(cmd->stderr_fd, "export: variable name too long\n");
        return -1;
    }
    
    strncpy(var_name, arg, var_len);
    var_name[var_len] = '\0';
    
    if (setenv(var_name, eq + 1, 1) != 0) {
        dprintf(cmd->stderr_fd, "export: failed to set environment variable\n");
        return -1;
    }
    
    return 0;
}

/** @brief Fonction d'exécution de la commande "unset".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Supprime une variable d'environnement de l'environnement du shell. En cas d'erreur (variable inexistante, etc.), un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */
int builtin_unset(processus_t* cmd) {
    if (cmd == NULL || cmd->argv[1] == NULL) {
        dprintf(cmd->stderr_fd, "unset: missing argument\n");
        return -1;
    }
    
    if (unsetenv(cmd->argv[1]) != 0) {
        dprintf(cmd->stderr_fd, "unset: failed to unset environment variable\n");
        return -1;
    }
    
    return 0;
}

/** @brief Fonction d'exécution de la commande "pwd".
 * @param cmd Pointeur vers la structure de commande à exécuter.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 * @details Affiche le répertoire de travail actuel (CWD) du processus sur la sortie standard *cmd->stdout*. En cas d'erreur, un message d'erreur est affiché sur *cmd->stderr* et la fonction retourne un code d'erreur.
 */
int builtin_pwd(processus_t* cmd) {
    if (cmd == NULL) return -1;
    
    char cwd[PATH_MAX];
    
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        dprintf(cmd->stderr_fd, "pwd: failed to get current working directory\n");
        return -1;
    }
    
    dprintf(cmd->stdout_fd, "%s\n", cwd);
    
    return 0;
}

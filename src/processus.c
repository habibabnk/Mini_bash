/** @file processus.c
 * @brief Implementation of process management functions
 * @author Habiba Benkemouche
 * @author Loubna El hafi
 * @date 2025-26
 * @details Implémentation des fonctions de gestion des processus.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <time.h>
#include <errno.h>

#include "processus.h"
#include "builtins.h"



int init_processus(processus_t* proc) {
    if (proc == NULL) return -1;

    proc->pid = 0;
    memset(proc->argv, 0, sizeof(proc->argv));
    memset(proc->envp, 0, sizeof(proc->envp));
    proc->path = NULL;
    proc->stdin_fd = 0;
    proc->stdout_fd = 1;
    proc->stderr_fd = 2;
    proc->status = 0;
    proc->is_background = 0;
    proc->invert = 0;
    memset(&proc->start_time, 0, sizeof(proc->start_time));
    memset(&proc->end_time, 0, sizeof(proc->end_time));
    proc->cf = NULL;

    return 0;
}

int init_control_flow(control_flow_t* cf) {
    if (cf == NULL) return -1;
    memset(cf, 0, sizeof(*cf));
    return 0;
}

processus_t* add_processus(command_line_t* cmdl, control_flow_mode_t mode) {
    if (cmdl == NULL) return NULL;
    if (cmdl->num_commands >= MAX_CMDS) return NULL;

    unsigned int idx = cmdl->num_commands;

    processus_t* p = &cmdl->commands[idx];
    control_flow_t* cf = &cmdl->flow[idx];

    if (init_processus(p) != 0) return NULL;
    if (init_control_flow(cf) != 0) return NULL;

    cf->proc = p;
    cf->cmdl = cmdl;
    p->cf = cf;

    if (idx > 0) {
        control_flow_t* prev = &cmdl->flow[idx - 1];
        if (mode == UNCONDITIONAL) prev->unconditionnal_next = cf;
        else if (mode == ON_SUCCESS) prev->on_success_next = cf;
        else if (mode == ON_FAILURE) prev->on_failure_next = cf;
    }

    cmdl->num_commands++;
    return p;
}


processus_t* next_processus(command_line_t* cmdl) {
    if (!cmdl) return NULL;
    if (cmdl->num_commands >= MAX_CMDS) return NULL;
    return &cmdl->commands[cmdl->num_commands];
}

int add_fd(command_line_t* cmdl, int fd) {
    if (cmdl == NULL || fd < 0) return -1;

    for (int i = 0; i < MAX_CMDS * 3 + 1; i++) {
        if (cmdl->opened_descriptors[i] == -1) {
            cmdl->opened_descriptors[i] = fd;
            return 0;
        }
    }
    return -1;
}

int close_fds(command_line_t* cmdl) {
    if (cmdl == NULL) return -1;

    for (int i = 0; i < MAX_CMDS * 3 + 1; i++) {
        if (cmdl->opened_descriptors[i] != -1) {
            close(cmdl->opened_descriptors[i]);
            cmdl->opened_descriptors[i] = -1;
        }
    }
    return 0;
}

int init_command_line(command_line_t* cmdl) {
    if (cmdl == NULL) return -1;

    memset(cmdl->command_line, 0, sizeof(cmdl->command_line));
    memset(cmdl->tokens, 0, sizeof(cmdl->tokens));

    for (int i = 0; i < MAX_CMDS; i++) {
        if (init_processus(&cmdl->commands[i]) != 0) return -1;
        if (init_control_flow(&cmdl->flow[i]) != 0) return -1;
    }

    cmdl->num_commands = 0;

    for (int i = 0; i < MAX_CMDS * 3 + 1; i++) cmdl->opened_descriptors[i] = -1;
    return 0;
}



static void child_close_opened_fds(processus_t* proc) {
    if (!proc || !proc->cf || !proc->cf->cmdl) return;
    command_line_t* cmdl = proc->cf->cmdl;

    for (int i = 0; i < MAX_CMDS * 3 + 1; i++) {
        int fd = cmdl->opened_descriptors[i];
        if (fd > 2) close(fd);
    }
}

static int child_setup_redirs(processus_t* proc) {
    if (proc->stdin_fd != 0) {
        if (dup2(proc->stdin_fd, 0) < 0) { perror("dup2"); return -1; }
    }
    if (proc->stdout_fd != 1) {
        if (dup2(proc->stdout_fd, 1) < 0) { perror("dup2"); return -1; }
    }
    if (proc->stderr_fd != 2) {
        if (dup2(proc->stderr_fd, 2) < 0) { perror("dup2"); return -1; }
    }
    return 0;
}


static pid_t spawn_forked(processus_t* proc) {
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return -1; }

    if (pid == 0) {
        if (child_setup_redirs(proc) != 0) _exit(1);
        child_close_opened_fds(proc);

        if (is_builtin(proc)) {
            int r = exec_builtin(proc);
            _exit(r == 0 ? 0 : 1);
        }

        execvp(proc->path, proc->argv);
        perror("execvp");
        _exit(127);
    }

    proc->pid = pid;
    return pid;
}

static void parent_close_proc_fds(processus_t* proc) {
    if (!proc) return;
    if (proc->stdin_fd > 2) close(proc->stdin_fd);
    if (proc->stdout_fd > 2) close(proc->stdout_fd);
    if (proc->stderr_fd > 2) close(proc->stderr_fd);
}



int launch_processus(processus_t* proc) {
    if (proc == NULL || proc->path == NULL) return -1;

    clock_gettime(CLOCK_REALTIME, &proc->start_time);

    /* builtins outside pipelines: run in parent */
    if (is_builtin(proc)) {
        int saved_in = dup(0);
        int saved_out = dup(1);
        int saved_err = dup(2);
        if (saved_in < 0 || saved_out < 0 || saved_err < 0) {
            perror("dup");
            return -1;
        }

        if (child_setup_redirs(proc) != 0) {
            dup2(saved_in, 0); dup2(saved_out, 1); dup2(saved_err, 2);
            close(saved_in); close(saved_out); close(saved_err);
            return -1;
        }

        int ret = exec_builtin(proc);
        proc->status = (ret == 0) ? 0 : 1;

        
        dup2(saved_in, 0); dup2(saved_out, 1); dup2(saved_err, 2);
        close(saved_in); close(saved_out); close(saved_err);

        clock_gettime(CLOCK_REALTIME, &proc->end_time);
        return 0;
    }

    pid_t pid = spawn_forked(proc);
    if (pid < 0) return -1;

    parent_close_proc_fds(proc);

    if (!proc->is_background) {
        int st;
        if (waitpid(pid, &st, 0) < 0) { perror("waitpid"); proc->status = 1; }
        else if (WIFEXITED(st)) proc->status = WEXITSTATUS(st);
        else if (WIFSIGNALED(st)) proc->status = 128 + WTERMSIG(st);
        else proc->status = 1;
    } else {
        proc->status = 0;
    }

    clock_gettime(CLOCK_REALTIME, &proc->end_time);
    return 0;
}



static int is_pipe_link(control_flow_t* a, control_flow_t* b) {
    if (!a || !b || !a->proc || !b->proc) return 0;
    
    return (a->proc->stdout_fd > 2) && (b->proc->stdin_fd > 2) && (a->unconditionnal_next == b);
}

static int launch_pipeline(control_flow_t* start, control_flow_t* end) {
    if (!start || !end) return -1;

    int background = end->proc->is_background ? 1 : 0;

    control_flow_t* cur = start;
    pid_t pids[MAX_CMDS];
    int np = 0;

    while (1) {
        clock_gettime(CLOCK_REALTIME, &cur->proc->start_time);

        pid_t pid = spawn_forked(cur->proc);
        if (pid < 0) return -1;

        parent_close_proc_fds(cur->proc);

        pids[np++] = pid;

        if (cur == end) break;
        cur = cur->unconditionnal_next;
        if (!cur) return -1;
    }

    int last_status = 0;

    if (!background) {
        for (int i = 0; i < np; i++) {
            int st;
            if (waitpid(pids[i], &st, 0) < 0) {
                perror("waitpid");
                st = 1;
                last_status = 1;
            } else {
                int code;
                if (WIFEXITED(st)) code = WEXITSTATUS(st);
                else if (WIFSIGNALED(st)) code = 128 + WTERMSIG(st);
                else code = 1;

                
                if (i == np - 1) last_status = code;
            }
        }
    } else {
        last_status = 0;
    }

    end->proc->status = last_status;
    clock_gettime(CLOCK_REALTIME, &end->proc->end_time);

    return 0;
}


int launch_command_line(command_line_t* cmdl) {
    if (cmdl == NULL || cmdl->num_commands == 0) return -1;

    control_flow_t* current = &cmdl->flow[0];

    while (current != NULL) {
        control_flow_t* start = current;
        control_flow_t* end = current;

        while (end->unconditionnal_next && is_pipe_link(end, end->unconditionnal_next)) {
            end = end->unconditionnal_next;
        }

        int rc;
        if (start != end) {
            rc = launch_pipeline(start, end);
        } else {
            rc = launch_processus(start->proc);
        }

        if (rc != 0) {
            close_fds(cmdl);
            return -1;
        }

       
        processus_t* status_proc = end->proc;

        int status = status_proc->status;
        if (start->proc->invert) {
            /* apply inversion to the whole command group (including pipelines) */
            status = (status == 0) ? 1 : 0;
        }

        control_flow_t* next = NULL;
        if (status == 0) {
            if (end->on_success_next) next = end->on_success_next;
            else next = end->unconditionnal_next;
        } else {
            if (end->on_failure_next) next = end->on_failure_next;
            else next = end->unconditionnal_next;
        }

        current = next;
    }

    close_fds(cmdl);
    return 0;
}

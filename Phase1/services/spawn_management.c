#include "common_services.h"

/* This function:
- - launches the local processes which will execute the program through SSH
- - setup the output redirection of child processes to dsmexec */
int spawn_local_procs(int num_procs, remote_proc_t proc_array[], int master_port, int argc, char *argv[])
{
  int ret = 0;

  fprintf(stdout,"=== Listener socket port is %i\n", master_port);
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!

  char hostname[MAX_STR];
  int ret_host = gethostname(hostname, sizeof(hostname));
  if (ret_host == -1) {
    return -1;
  }

  char *dsm_bin = getenv("DSM_BIN");

  for(int proc_idx = 0 ; proc_idx < num_procs ; proc_idx++){
    fprintf(stdout,"=== Launching process %i/%i on machine: %s for command: %s\n",
	    proc_idx,
	    num_procs,
	    proc_array[proc_idx].machine,
	    argv[2]);
    fflush(NULL);

    proc_array[proc_idx].rank = proc_idx;
    proc_array[proc_idx].stdout_pipe[0] = -1;
    proc_array[proc_idx].stdout_pipe[1] = -1;
    proc_array[proc_idx].stderr_pipe[0] = -1;
    proc_array[proc_idx].stderr_pipe[1] = -1;

    int ret_out = pipe(proc_array[proc_idx].stdout_pipe);
    if (ret_out == -1) {
      return -1;
    }

    int ret_err = pipe(proc_array[proc_idx].stderr_pipe);
    if (ret_err == -1) {
      return -1;
    }

    pid_t pid = fork();
    if (pid == -1) {
      return -1;
    }

    if (pid == 0) {
      /* enfant local: redirection de stdout et stderr vers l'ecriture des tubes */
      int ret_dup_out = dup2(proc_array[proc_idx].stdout_pipe[1], STDOUT_FILENO);
      if (ret_dup_out == -1) {
        _exit(EXIT_FAILURE);
      }

      int ret_dup_err = dup2(proc_array[proc_idx].stderr_pipe[1], STDERR_FILENO);
      if (ret_dup_err == -1) {
        _exit(EXIT_FAILURE);
      }

      /* fermeture des extremites de tubes encore ouvertes dans l'enfant */
      for (int i = 0; i <= proc_idx; i++) {
        if (proc_array[i].stdout_pipe[0] >= 0) {
          close(proc_array[i].stdout_pipe[0]);
        }
        if (proc_array[i].stdout_pipe[1] >= 0) {
          close(proc_array[i].stdout_pipe[1]);
        }
        if (proc_array[i].stderr_pipe[0] >= 0) {
          close(proc_array[i].stderr_pipe[0]);
        }
        if (proc_array[i].stderr_pipe[1] >= 0) {
          close(proc_array[i].stderr_pipe[1]);
        }
      }

      char env_rank[64];
      char env_num[64];
      char env_host[MAX_STR + 32];
      char env_port[64];

      snprintf(env_rank, sizeof(env_rank), "DSMEXEC_RANKID=%d", proc_idx);
      snprintf(env_num, sizeof(env_num), "DSMEXEC_RANKNUM=%d", num_procs);
      snprintf(env_host, sizeof(env_host), "DSMEXEC_HOSTNAME=%s", hostname);
      snprintf(env_port, sizeof(env_port), "DSMEXEC_PORTNUM=%d", master_port);

      char cmd_path[MAX_STR * 2];
      if (dsm_bin != NULL && dsm_bin[0] != '\0' && argv[2][0] != '/') {
        size_t len = strlen(dsm_bin);
        if (dsm_bin[len - 1] == '/') {
          snprintf(cmd_path, sizeof(cmd_path), "%s%s", dsm_bin, argv[2]);
        } else {
          snprintf(cmd_path, sizeof(cmd_path), "%s/%s", dsm_bin, argv[2]);
        }
      } else {
        snprintf(cmd_path, sizeof(cmd_path), "%s", argv[2]);
      }

      int cmd_argc = argc - 2;
      int ssh_argc = 2 + 1 + 4 + cmd_argc + 1;
      char **ssh_argv = malloc((size_t)ssh_argc * sizeof(char *));
      if (ssh_argv == NULL) {
        _exit(EXIT_FAILURE);
      }

      int idx = 0;
      ssh_argv[idx++] = "ssh";
      ssh_argv[idx++] = proc_array[proc_idx].machine;
      ssh_argv[idx++] = "env";
      ssh_argv[idx++] = env_rank;
      ssh_argv[idx++] = env_num;
      ssh_argv[idx++] = env_host;
      ssh_argv[idx++] = env_port;
      ssh_argv[idx++] = cmd_path;

      for (int i = 1; i < cmd_argc; i++) {
        ssh_argv[idx++] = argv[2 + i];
      }
      ssh_argv[idx] = NULL;

      execvp("ssh", ssh_argv);
      _exit(EXIT_FAILURE);
    }

    /* Parent (dsmexec) : garde [0] ouvert pour lire a l'etape 4, ferme [1] */
    proc_array[proc_idx].local_pid = pid;
    close(proc_array[proc_idx].stdout_pipe[1]);
    close(proc_array[proc_idx].stderr_pipe[1]);
    proc_array[proc_idx].stdout_pipe[1] = -1;
    proc_array[proc_idx].stderr_pipe[1] = -1;
  }

  return ret;
}
#include "common_services.h"

/* This function:
 * - launches the local processes which will execute the program through SSH
 * - setup the output redirection of child processes to dsmexec */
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
      /* Enfant local : redirection de stdout et stderr vers l'écriture des tubes */
      int ret_dup_out = dup2(proc_array[proc_idx].stdout_pipe[1], STDOUT_FILENO);
      if (ret_dup_out == -1) {
        exit(EXIT_FAILURE);
      }

      int ret_dup_err = dup2(proc_array[proc_idx].stderr_pipe[1], STDERR_FILENO);
      if (ret_dup_err == -1) {
        exit(EXIT_FAILURE);
      }

      /* Fermeture des extrémités de tubes dans l'enfant */
      for (int i = 0; i <= proc_idx; i++) {
        close(proc_array[i].stdout_pipe[0]);
        close(proc_array[i].stdout_pipe[1]);
        close(proc_array[i].stderr_pipe[0]);
        close(proc_array[i].stderr_pipe[1]);
      }

      char rank_str[32];
      char num_str[32];
      char port_str[32];
      snprintf(rank_str, sizeof(rank_str), "%d", proc_idx);
      snprintf(num_str, sizeof(num_str), "%d", num_procs);
      snprintf(port_str, sizeof(port_str), "%d", master_port);

      setenv("DSMEXEC_RANKID", rank_str, 1);
      setenv("DSMEXEC_RANKNUM", num_str, 1);
      setenv("DSMEXEC_HOSTNAME", hostname, 1);
      setenv("DSMEXEC_PORTNUM", port_str, 1);

      int cmd_argc = argc - 2;
      int ssh_argc = cmd_argc + 3;
      char **ssh_argv = malloc((size_t)ssh_argc * sizeof(char *));
      if (ssh_argv == NULL) {
        exit(EXIT_FAILURE);
      }

      char cmd_path[MAX_STR];
      if (dsm_bin != NULL) {
        snprintf(cmd_path, sizeof(cmd_path), "%s/%s", dsm_bin, argv[2]);
      } else {
        snprintf(cmd_path, sizeof(cmd_path), "%s", argv[2]);
      }

      ssh_argv[0] = "ssh";
      ssh_argv[1] = proc_array[proc_idx].machine;
      ssh_argv[2] = cmd_path;
      for (int i = 1; i < cmd_argc; i++) {
        ssh_argv[2 + i] = argv[2 + i];
      }
      ssh_argv[ssh_argc - 1] = NULL;

      execvp("ssh", ssh_argv);
      exit(EXIT_FAILURE);
    }


    /* Parent (dsmexec) : garde [0] ouvert pour lire à l'étape 4, ferme [1] */
    proc_array[proc_idx].local_pid = pid;
    close(proc_array[proc_idx].stdout_pipe[1]);
    close(proc_array[proc_idx].stderr_pipe[1]);
    proc_array[proc_idx].stdout_pipe[1] = -1;
    proc_array[proc_idx].stderr_pipe[1] = -1;
  }

  return ret;
}

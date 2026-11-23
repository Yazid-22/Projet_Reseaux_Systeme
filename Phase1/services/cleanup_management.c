#include "common_services.h"
#include <sys/wait.h>
/* This function is called at the end of the program. It frees and releases all
 * allocated resources. */
int cleanup(int num_procs, remote_proc_t proc_array[], void *extra)
{

  fprintf(stdout,"=== dsmexec cleanup ...\n");

  if (extra) {
    /* If we have a thread (probably because we enabled write_to_pipes()), join it */
    pthread_join(*(pthread_t *)extra, NULL);
  }

  if (proc_array != NULL) {
    for (int i = 0; i < num_procs; i++) {
      if (proc_array[i].fd_client >= 0) {
        close(proc_array[i].fd_client);
        proc_array[i].fd_client = -1;
      }
      if (proc_array[i].stdout_pipe[0] >= 0) {
        close(proc_array[i].stdout_pipe[0]);
        proc_array[i].stdout_pipe[0] = -1;
      }
      if (proc_array[i].stdout_pipe[1] >= 0) {
        close(proc_array[i].stdout_pipe[1]);
        proc_array[i].stdout_pipe[1] = -1;
      }
      if (proc_array[i].stderr_pipe[0] >= 0) {
        close(proc_array[i].stderr_pipe[0]);
        proc_array[i].stderr_pipe[0] = -1;
      }
      if (proc_array[i].stderr_pipe[1] >= 0) {
        close(proc_array[i].stderr_pipe[1]);
        proc_array[i].stderr_pipe[1] = -1;
      }
      if (proc_array[i].local_pid > 0) {
        pid_t w;
        do {
          w = waitpid(proc_array[i].local_pid, NULL, 0);
        } while (w == -1 && errno == EINTR);
        proc_array[i].local_pid = -1;
      }
      if (proc_array[i].connect_info != NULL) {
        free(proc_array[i].connect_info);
        proc_array[i].connect_info = NULL;
      }
    }
    free(proc_array);
  }

  fprintf(stdout,"=== Done\n");
  return 0;
}


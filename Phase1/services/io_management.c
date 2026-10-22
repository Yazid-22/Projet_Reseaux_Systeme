#include "common_services.h"
#include <poll.h>

/* This function is the main loop of the program dsmexec. Once all remote
 * processes are launched, it waits for data on all file descriptors (pipes of
 * children outputs, network, signals, ...).
 * Dsmexec stays in this function until all child processes are not finished.
 */
int wait_for_all_io(int num_procs, remote_proc_t proc_array[], int master_fd)
{
  int ret = 0;

  fprintf(stdout,"=== Call to wait_for_all_io\n");
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!
  
  
  return ret;
}


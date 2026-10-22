#include "common_services.h"

/* This function:
 * - launches the local processes which will execute the program through SSH
 * - setup the output redirection of child processes to dsmexec */
int spawn_local_procs(int num_procs, remote_proc_t proc_array[], int master_port, int argc, char *argv[])
{
  int ret = 0;

  fprintf(stdout,"=== Listener socket port is %i\n", master_port);
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!
  
  for(int proc_idx = 0 ; proc_idx < num_procs ; proc_idx++){
    fprintf(stdout,"=== Launching process %i/%i on machine: %s for command: %s\n",
	    proc_idx,
	    num_procs,
	    proc_array[proc_idx].machine,
	    argv[2]);
    
    proc_array[proc_idx].stdout_pipe[0] = -1;
    proc_array[proc_idx].stdout_pipe[1] = -1;
    proc_array[proc_idx].stderr_pipe[0] = -1;
    proc_array[proc_idx].stderr_pipe[1] = -1;    
  }
      
  return ret;
}

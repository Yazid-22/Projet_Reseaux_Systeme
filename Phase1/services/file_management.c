#include "common_services.h"

/* This function reads the content of the file with the path in machinefile and
 * fills the parameters num_procs and proc_array accordingly. */
int file_management(const char *machinefile, int *num_procs, remote_proc_t **proc_array)
{
  int ret = 0;

  fprintf(stdout,"=== Opening file: %s\n",machinefile);
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!
  
  *num_procs = 3;
  *proc_array = (remote_proc_t *)calloc(*num_procs,sizeof(remote_proc_t));
  
  for(int proc_idx = 0 ; proc_idx < *num_procs ; proc_idx++){
    strcpy((*proc_array)[proc_idx].machine,"localhost");
    (*proc_array)[proc_idx].rank = proc_idx;
  }
  
  return ret;
}


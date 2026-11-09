#include "common_services.h"

/* This function reads the content of the file with the path in machinefile and
 * fills the parameters num_procs and proc_array accordingly. */
int file_management(const char *machinefile, int *num_procs, remote_proc_t **proc_array)
{
  int ret = 0;
  char ligne[MAX_STR];
  int count = 0;

  FILE *f = fopen(machinefile,"r");
  if(f == NULL)
  {
    return -1;
  }

  fprintf(stdout,"=== Opening file: %s\n",machinefile);
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!
  
  
  while(fgets(ligne,MAX_STR,f) != NULL)
  {
    int n = strlen(ligne);
    
    if(n > 0 && ligne[n-1] == '\n')
    {
      ligne[n-1] = '\0';
      n--;
    }
    
    
    if(n > 0) 
    {
        count++;
    }
  }

  *num_procs = count;
  *proc_array = (remote_proc_t *)calloc(*num_procs,sizeof(remote_proc_t));
  if(*proc_array == NULL)
  {
    fclose(f); 
    return -1;
  }
  
  rewind(f);
  int proc_idx = 0;
  
  
  while(fgets(ligne, MAX_STR, f) != NULL)
  {
    int n = strlen(ligne);
    
    if (n > 0 && ligne[n-1] == '\n') {
      ligne[n-1] = '\0';
      n--;
    }
    
    if (n > 0) {
      strcpy((*proc_array)[proc_idx].machine, ligne);
      (*proc_array)[proc_idx].rank = proc_idx;
      proc_idx++;
    }
  }

  fclose(f);
  
  return ret;
}
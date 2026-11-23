#include "common_services.h"
#include <signal.h>
#include <sys/wait.h>
/* Function to handle (or setup the handle of) the terminaison of child
 * processes. At the beginning of the project, you may not see what this
 * function should do, but you will (hopefuly) realize it later during the
 * project. */


static void sigchld_handler(int signum)
{
  (void)signum;
  while (waitpid(-1, NULL, WNOHANG) > 0) {
  }
}

 int childprocs_mgmt_setup(void)
{
  fprintf(stdout, "=== Call to childprocs_mgmt_setup\n");
  fflush(NULL);

  struct sigaction action;
  memset(&action, 0, sizeof(struct sigaction));
  action.sa_handler = sigchld_handler;
  sigemptyset(&action.sa_mask);
  action.sa_flags = SA_RESTART;

  int ret = sigaction(SIGCHLD, &action, NULL);
  if (ret == -1) {
    return -1;
  }

  return 0;
}


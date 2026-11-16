#include "common_services.h"

/* This function creates the master socket and fills the port number in the
 * port_num parameter. Maybe its return value isn't only a success/error
 * code... */
int socket_creation(int *port_num)
{

  int sock_fd = socket(AF_INET,SOCK_STREAM,0);
  if(sock_fd == -1)
  {
    return -1;
  }
  
  struct sockaddr_in server_addr;
  memset(&server_addr,0,sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(0); 

  int ret1 = bind(sock_fd,(struct sockaddr*)&server_addr,sizeof(server_addr));
  if(ret1 == -1)
  {
    close(sock_fd);
    return -1;
  }
  socklen_t addr_len = sizeof(server_addr);
  int ret_sock = getsockname(sock_fd,(struct sockaddr*)&server_addr,&addr_len);
  if(ret_sock == -1)
  {
    close(sock_fd);
    return -1;
  }
  *port_num = ntohs(server_addr.sin_port);

  int ret2 = listen(sock_fd,1024);
  if(ret2 == -1)
  {
    close(sock_fd);
    return -1;
  }

  fprintf(stdout,"listening socket created on port: %d\n", *port_num);
  fflush(NULL);

  return sock_fd; 
}

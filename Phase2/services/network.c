#include "dsm_impl.h"

/* Mettre dans ce fichier les fonctions reseau */

int write_exact(int fd, const void* buf, size_t taille)
{
   const char *p = buf;
  size_t pos = 0;

  while (pos < taille) {
    ssize_t n = write(fd, p + pos, taille - pos);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    if (n == 0)
      return -1;
    pos += (size_t)n;
  }
  return 0;
}


int read_exact(int fd, void* buf, size_t taille)
{
  char *p = buf;
  size_t pos = 0;

  while (pos < taille) {
    ssize_t n = read(fd, p + pos, taille - pos);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    if (n == 0)
      return 1;
    pos += (size_t)n;
  }
  return 0;
}

int socket_creation(int *port_num, int type) 
{
   if (port_num == NULL)
    return -1;

  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0)
    return -1;

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons((uint16_t)(*port_num));

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    close(fd);
    return -1;
  }

  socklen_t len = sizeof(addr);
  if (getsockname(fd, (struct sockaddr *)&addr, &len) < 0) {
    close(fd);
    return -1;
  }
  *port_num = (int)ntohs(addr.sin_port);

  if (listen(fd, 128) < 0) {
    close(fd);
    return -1;
  }

  return fd;
}

int connect_to_host(const char *machine, int port)
{
  char port_str[16];
  snprintf(port_str, sizeof(port_str), "%d", port);

  struct addrinfo hints;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  struct addrinfo *res = NULL;
  if (getaddrinfo(machine, port_str, &hints, &res) != 0 || res == NULL)
    return -1;

  int fd = -1;
  for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
    fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
    if (fd < 0)
      continue;
    if (connect(fd, p->ai_addr, p->ai_addrlen) == 0)
      break;
    close(fd);
    fd = -1;
  }

  freeaddrinfo(res);
  return fd;
}


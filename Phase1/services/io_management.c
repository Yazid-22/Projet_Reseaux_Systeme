#include "common_services.h"
#include <poll.h>

/* This function is the main loop of the program dsmexec. Once all remote
 * processes are launched, it waits for data on all file descriptors (pipes of
 * children outputs, network, signals, ...).
 * Dsmexec stays in this function until all child processes are not finished.
 */

static void print_formatted(int rank, const char *machine, const char *stream_name,
                            const char *buf, ssize_t len)
{
  for (ssize_t i = 0; i < len; ) {
    fprintf(stdout, "[Proc %2d : %s : %s] ", rank, machine, stream_name);
    while (i < len) {
      char c = buf[i++];
      fprintf(stdout, "%c", c);
      if (c == '\n') {
        break;
      }
    }
  }
  fflush(stdout);
}


static int read_exact(int fd, void *buf, size_t nbytes)
{
  uint8_t *ptr = (uint8_t *)buf;
  size_t remaining = nbytes;

  while (remaining > 0) {
    ssize_t n;
    do {
      n = read(fd, ptr, remaining);
    } while ((n == -1) && (errno == EINTR));

    if (n <= 0) {
      return -1;
    }

    ptr += (size_t)n;
    remaining -= (size_t)n;
  }

  return 0;
}


static int write_exact(int fd, const void *buf, size_t nbytes)
{
  const uint8_t *ptr = (const uint8_t *)buf;
  size_t remaining = nbytes;

  while (remaining > 0) {
    ssize_t n;
    do {
      n = write(fd, ptr, remaining);
    } while ((n == -1) && (errno == EINTR));

    if (n <= 0) {
      return -1;
    }

    ptr += (size_t)n;
    remaining -= (size_t)n;
  }

  return 0;
}



static int handle_client_connection(int master_fd, int num_procs,
                                  remote_proc_t proc_array[], int *connected_count)
{
  int client_fd;
  do {
    client_fd = accept(master_fd, NULL, NULL);
  } while ((client_fd == -1) && (errno == EINTR));

  if (client_fd < 0) {
    return -1;
  }

  int rank = -1;
  if (read_exact(client_fd, &rank, sizeof(rank)) != 0 ||
      rank < 0 || rank >= num_procs) {
    close(client_fd);
    return -1;
  }

  proc_array[rank].fd_client = client_fd;

  size_t info_size = 0;
  if (read_exact(client_fd, &info_size, sizeof(info_size)) != 0) {
    close(client_fd);
    proc_array[rank].fd_client = -1;
    return -1;
  }

  proc_array[rank].connect_info_size = info_size;
  proc_array[rank].connect_info = NULL;

  if (info_size > 0) {
    proc_array[rank].connect_info = malloc(info_size);
    if (proc_array[rank].connect_info == NULL) {
      close(client_fd);
      proc_array[rank].fd_client = -1;
      return -1;
    }

    if (read_exact(client_fd, proc_array[rank].connect_info, info_size) != 0) {
      free(proc_array[rank].connect_info);
      proc_array[rank].connect_info = NULL;
      close(client_fd);
      proc_array[rank].fd_client = -1;
      return -1;
    }
  }

  (*connected_count)++;

  if (*connected_count == num_procs) {
    for (int dst = 0; dst < num_procs; dst++) {
      if (proc_array[dst].fd_client >= 0) {
        for (int src = 0; src < num_procs; src++) {
          if (proc_array[src].connect_info_size > 0 &&
              proc_array[src].connect_info != NULL) {
            if (write_exact(proc_array[dst].fd_client,
                            proc_array[src].connect_info,
                            proc_array[src].connect_info_size) != 0) {
              return -1;
            }
          }
        }
        close(proc_array[dst].fd_client);
        proc_array[dst].fd_client = -1;
      }
    }
  }

  return 0;
}

 int wait_for_all_io(int num_procs, remote_proc_t proc_array[], int master_fd)
{
  int ret = 0;

  fprintf(stdout,"=== Call to wait_for_all_io\n");
  fflush(NULL); // DO NOT REMOVE OR COMMENT THIS LINE!
  for (int i = 0; i < num_procs; i++) {
    proc_array[i].fd_client = -1;
    proc_array[i].connect_info = NULL;
    proc_array[i].connect_info_size = 0;
  }

  int pipe_nfds = num_procs * 2;
  int has_master = (master_fd >= 0) ? 1 : 0;
  int nfds = pipe_nfds + has_master;

  struct pollfd *fds = malloc((size_t)nfds * sizeof(struct pollfd));
  if (fds == NULL) {
    return -1;
  }

  int open_pipes = 0;
  for (int i = 0; i < num_procs; i++) {
    fds[2 * i].fd = proc_array[i].stdout_pipe[0];
    fds[2 * i].events = POLLIN;
    fds[2 * i].revents = 0;
    if (fds[2 * i].fd >= 0) {
      open_pipes++;
    }

    fds[2 * i + 1].fd = proc_array[i].stderr_pipe[0];
    fds[2 * i + 1].events = POLLIN;
    fds[2 * i + 1].revents = 0;
    if (fds[2 * i + 1].fd >= 0) {
      open_pipes++;
    }
  }

  if (has_master) {
    fds[pipe_nfds].fd = master_fd;
    fds[pipe_nfds].events = POLLIN;
    fds[pipe_nfds].revents = 0;
  }

  int connected_count = 0;
  char buf[1024];

  while (open_pipes > 0) {
    int p_ret;
    do {
      p_ret = poll(fds, (nfds_t)nfds, -1);
    } while ((p_ret == -1) && (errno == EINTR));

    if (p_ret == -1) {
      free(fds);
      return -1;
    }

    for (int idx = 0; idx < nfds; idx++) {
      if (fds[idx].fd < 0 || fds[idx].revents == 0) {
        continue;
      }

      if (has_master && idx == pipe_nfds) {
        if (handle_client_connection(master_fd, num_procs,
                                   proc_array, &connected_count) != 0) {
          ret = -1;
        }
        fds[idx].revents = 0;
        continue;
      }

      int proc_idx = idx / 2;
      int is_stderr = idx % 2;
      const char *stream_name = is_stderr ? "stderr" : "stdout";

      ssize_t n;
      do {
        n = read(fds[idx].fd, buf, sizeof(buf));
      } while ((n == -1) && (errno == EINTR));

      if (n > 0) {
        print_formatted(proc_array[proc_idx].rank,
                        proc_array[proc_idx].machine,
                        stream_name,
                        buf,
                        n);
      } else if (n == 0) {
        close(fds[idx].fd);
        fds[idx].fd = -1;
        if (is_stderr) {
          proc_array[proc_idx].stderr_pipe[0] = -1;
        } else {
          proc_array[proc_idx].stdout_pipe[0] = -1;
        }
        open_pipes--;
      } else {
        close(fds[idx].fd);
        fds[idx].fd = -1;
        if (is_stderr) {
          proc_array[proc_idx].stderr_pipe[0] = -1;
        } else {
          proc_array[proc_idx].stdout_pipe[0] = -1;
        }
        open_pipes--;
        ret = -1;
      }

      fds[idx].revents = 0;
    }
  }

  for (int i = 0; i < num_procs; i++) {
    if (proc_array[i].fd_client >= 0) {
      close(proc_array[i].fd_client);
      proc_array[i].fd_client = -1;
    }
  }

  free(fds);
  return ret;
}



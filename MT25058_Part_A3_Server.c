#include "common.h"

typedef struct {
  int connfd;
  size_t message_size;
} server_thread_args_t;

void handle_notifications(int fd) {
  struct msghdr msg;
  struct cmsghdr *cm;
  char control[1024];
  struct sock_extended_err *see;
  struct pollfd pfd;

  pfd.fd = fd;
  pfd.events = POLLERR;

  while (poll(&pfd, 1, 0) > 0) {
    if (!(pfd.revents & POLLERR))
      break;

    memset(&msg, 0, sizeof(msg));
    msg.msg_control = control;
    msg.msg_controllen = sizeof(control);

    if (recvmsg(fd, &msg, MSG_ERRQUEUE) < 0) {
      if (errno != EAGAIN)
        perror("recvmsg MSG_ERRQUEUE");
      break;
    }

    for (cm = CMSG_FIRSTHDR(&msg); cm; cm = CMSG_NXTHDR(&msg, cm)) {
      if (cm->cmsg_level == SOL_IP && cm->cmsg_type == IP_RECVERR) {
        see = (struct sock_extended_err *)CMSG_DATA(cm);
        if (see->ee_origin == SO_EE_ORIGIN_ZEROCOPY) {
          // Zero-copy notification received
          // see->ee_data to see->ee_info is the range of cookies completed
        }
      }
    }
  }
}

void *handle_client(void *arg) {
  server_thread_args_t *args = (server_thread_args_t *)arg;
  int connfd = args->connfd;
  size_t message_size = args->message_size;
  free(args);

  int opt = 1;
  if (setsockopt(connfd, SOL_SOCKET, SO_ZEROCOPY, &opt, sizeof(opt)) < 0) {
    perror("setsockopt SO_ZEROCOPY (Zero-copy might not be supported on this "
           "kernel)");
    // Fallback to normal sendmsg if zero-copy fails, but for assignment we
    // expect it to work.
  }

  Packet *pkt = create_packet(message_size);

  struct msghdr msg;
  struct iovec iov[NUM_FIELDS];
  memset(&msg, 0, sizeof(msg));
  msg.msg_iov = iov;
  msg.msg_iovlen = NUM_FIELDS;

  for (int i = 0; i < NUM_FIELDS; i++) {
    iov[i].iov_base = pkt->fields[i];
    iov[i].iov_len = pkt->sizes[i];
  }

  while (1) {
    // --- ZERO-COPY: MSG_ZEROCOPY flag avoids user->kernel copy ---
    ssize_t sent = sendmsg(connfd, &msg, MSG_ZEROCOPY);
    if (sent <= 0) {
      if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        handle_notifications(connfd);
        continue;
      }
      break;
    }

    // To keep the error queue from overflowing and to properly "zero-copy",
    // we should periodically check for completion.
    handle_notifications(connfd);
  }

  free_packet(pkt);
  close(connfd);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s <port> <message_size>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int port = atoi(argv[1]);
  size_t message_size = atoll(argv[2]);
  int listenfd = setup_server_socket(port);

  printf("A3 Server (Zero-Copy) listening on port %d, message size %zu\n", port,
         message_size);

  while (1) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int connfd = accept(listenfd, (struct sockaddr *)&client_addr, &client_len);
    if (connfd < 0) {
      perror("accept");
      continue;
    }

    server_thread_args_t *args = malloc(sizeof(server_thread_args_t));
    args->connfd = connfd;
    args->message_size = message_size;

    pthread_t tid;
    if (pthread_create(&tid, NULL, handle_client, args) != 0) {
      perror("pthread_create");
      close(connfd);
      free(args);
    } else {
      pthread_detach(tid);
    }
  }

  close(listenfd);
  return 0;
}

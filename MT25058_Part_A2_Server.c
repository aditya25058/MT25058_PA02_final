#include "common.h"

typedef struct {
  int connfd;
  size_t message_size;
} server_thread_args_t;

void *handle_client(void *arg) {
  server_thread_args_t *args = (server_thread_args_t *)arg;
  int connfd = args->connfd;
  size_t message_size = args->message_size;
  free(args);

  Packet *pkt = create_packet(message_size);

  // One-Copy Implementation:
  // We use sendmsg() with iovecs to send each field directly from its heap
  // allocation. This eliminates the user-space serialization (Copy 1). The
  // kernel still performs one copy from user buffers to kernel space.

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
    // --- ELIMINATED: User Space Serialization ---

    // --- REMAINING COPY: User -> Kernel Copy (via sendmsg) ---
    ssize_t sent = sendmsg(connfd, &msg, 0);
    if (sent <= 0) {
      if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        continue;
      }
      break;
    }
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

  printf("A2 Server (One-Copy) listening on port %d, message size %zu\n", port,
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

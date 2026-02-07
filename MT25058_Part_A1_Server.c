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
  char *linear_buffer = malloc(message_size);
  if (!linear_buffer) {
    perror("malloc linear_buffer");
    free_packet(pkt);
    close(connfd);
    return NULL;
  }

  // Two-Copy Implementation:
  // Copy 1: Serialize struct fields into a linear user buffer
  // Copy 2: Kernel copies from user buffer to kernel socket buffer (send)

  while (1) {
    // --- COPY 1: User Space Serialization ---
    size_t offset = 0;
    for (int i = 0; i < NUM_FIELDS; i++) {
      memcpy(linear_buffer + offset, pkt->fields[i], pkt->sizes[i]);
      offset += pkt->sizes[i];
    }

    // --- COPY 2: User -> Kernel Copy (Standard send) ---
    ssize_t sent = send(connfd, linear_buffer, message_size, 0);
    if (sent <= 0) {
      if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        continue;
      }
      break; // Client disconnected or error
    }
  }

  free(linear_buffer);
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

  printf("A1 Server (Two-Copy) listening on port %d, message size %zu\n", port,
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

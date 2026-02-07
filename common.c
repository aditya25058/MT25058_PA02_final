#include "common.h"

void die(const char *msg) {
  perror(msg);
  exit(EXIT_FAILURE);
}

int setup_server_socket(int port) {
  int sockfd;
  struct sockaddr_in server_addr;

  if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    die("socket");
  }

  int opt = 1;
  if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    die("setsockopt");
  }

  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(port);

  if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    die("bind");
  }

  if (listen(sockfd, 1024) < 0) {
    die("listen");
  }

  return sockfd;
}

int setup_client_socket(const char *ip, int port) {
  int sockfd;
  struct sockaddr_in server_addr;

  if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    die("socket");
  }

  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);

  if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0) {
    die("inet_pton");
  }

  if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    die("connect");
  }

  return sockfd;
}

void generate_random_string(char *str, size_t size) {
  const char charset[] =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  for (size_t i = 0; i < size; i++) {
    int key = rand() % (int)(sizeof(charset) - 1);
    str[i] = charset[key];
  }
}

Packet *create_packet(size_t total_size) {
  Packet *pkt = malloc(sizeof(Packet));
  if (!pkt)
    die("malloc packet");

  pkt->total_size = total_size;
  size_t base_size = total_size / (size_t)NUM_FIELDS;
  size_t remainder = total_size % (size_t)NUM_FIELDS;

  for (int i = 0; i < NUM_FIELDS; i++) {
    pkt->sizes[i] = base_size + (i < (int)remainder ? 1 : 0);
    pkt->fields[i] = malloc(pkt->sizes[i]);
    if (!pkt->fields[i])
      die("malloc field");
    generate_random_string(pkt->fields[i], pkt->sizes[i]);
  }
  return pkt;
}

void free_packet(Packet *pkt) {
  if (!pkt)
    return;
  for (int i = 0; i < NUM_FIELDS; i++) {
    free(pkt->fields[i]);
  }
  free(pkt);
}

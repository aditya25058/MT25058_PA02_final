#include "common.h"
#include <sys/time.h>

typedef struct {
  char *ip;
  int port;
  size_t message_size;
  int duration;
  long long total_bytes;
  long long total_msgs;
} client_thread_args_t;

void *client_thread_func(void *arg) {
  client_thread_args_t *args = (client_thread_args_t *)arg;
  int sockfd = setup_client_socket(args->ip, args->port);

  char *buffer = malloc(args->message_size);
  if (!buffer)
    die("malloc buffer");

  struct timeval start, end;
  gettimeofday(&start, NULL);
  time_t start_time = time(NULL);

  while (time(NULL) - start_time < args->duration) {
    size_t received = 0;
    while (received < args->message_size) {
      ssize_t n =
          recv(sockfd, buffer + received, args->message_size - received, 0);
      if (n <= 0)
        break;
      received += n;
    }
    if (received < args->message_size)
      break;
    args->total_bytes += received;
    args->total_msgs++;
  }

  gettimeofday(&end, NULL);
  close(sockfd);
  free(buffer);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 6) {
    fprintf(stderr,
            "Usage: %s <server_ip> <server_port> <message_size> <threads> "
            "<duration>\n",
            argv[0]);
    exit(EXIT_FAILURE);
  }

  char *ip = argv[1];
  int port = atoi(argv[2]);
  size_t message_size = atoll(argv[3]);
  int threads_count = atoi(argv[4]);
  int duration = atoi(argv[5]);

  pthread_t *tids = malloc(threads_count * sizeof(pthread_t));
  client_thread_args_t *args =
      malloc(threads_count * sizeof(client_thread_args_t));

  for (int i = 0; i < threads_count; i++) {
    args[i].ip = ip;
    args[i].port = port;
    args[i].message_size = message_size;
    args[i].duration = duration;
    args[i].total_bytes = 0;
    args[i].total_msgs = 0;
    pthread_create(&tids[i], NULL, client_thread_func, &args[i]);
  }

  long long total_bytes = 0;
  long long total_msgs = 0;
  for (int i = 0; i < threads_count; i++) {
    pthread_join(tids[i], NULL);
    total_bytes += args[i].total_bytes;
    total_msgs += args[i].total_msgs;
  }

  double throughput_gbps = (double)total_bytes * 8 / (duration * 1e9);
  double latency_us =
      (total_msgs > 0) ? ((double)duration * 1e6 / total_msgs) : 0;

  printf("Throughput: %.4f Gbps\n", throughput_gbps);
  printf("Latency: %.4f us\n", latency_us);

  free(tids);
  free(args);
  return 0;
}

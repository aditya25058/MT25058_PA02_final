#ifndef COMMON_H
#define COMMON_H

#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <linux/errqueue.h>
#include <linux/net_tstamp.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#define NUM_FIELDS 8

// The message structure sent by the server
typedef struct {
  char *fields[NUM_FIELDS];
  size_t sizes[NUM_FIELDS];
  size_t total_size;
} Packet;

// Function prototypes
void die(const char *msg);
int setup_server_socket(int port);
int setup_client_socket(const char *ip, int port);
void generate_random_string(char *str, size_t size);
void free_packet(Packet *pkt);
Packet *create_packet(size_t total_size);

#endif

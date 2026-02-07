CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
LDFLAGS = -pthread

SRCS = MT25058_Part_A1_Client.c MT25058_Part_A1_Server.c \
       MT25058_Part_A2_Client.c MT25058_Part_A2_Server.c \
       MT25058_Part_A3_Client.c MT25058_Part_A3_Server.c \
       common.c

OBJS = $(SRCS:.c=.o)
COMMON_OBJ = common.o

TARGETS = MT25058_Part_A1_Client MT25058_Part_A1_Server \
          MT25058_Part_A2_Client MT25058_Part_A2_Server \
          MT25058_Part_A3_Client MT25058_Part_A3_Server

# Include roll number as comment as requested
# Roll Number: MT25058

all: $(TARGETS)

%.o: %.c common.h
	$(CC) $(CFLAGS) -c $< -o $@

MT25058_Part_A1_Client: MT25058_Part_A1_Client.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

MT25058_Part_A1_Server: MT25058_Part_A1_Server.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

MT25058_Part_A2_Client: MT25058_Part_A2_Client.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

MT25058_Part_A2_Server: MT25058_Part_A2_Server.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

MT25058_Part_A3_Client: MT25058_Part_A3_Client.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

MT25058_Part_A3_Server: MT25058_Part_A3_Server.o $(COMMON_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

clean:
	rm -f $(OBJS) $(TARGETS)

# Executable name (on Windows, program.exe is created)
TARGET = program
SRCS = main.c smm_object.c smm_database.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# rebuild when a header changes
$(OBJS): smm_common.h smm_object.h smm_database.h

clean:
	rm -f $(OBJS) $(TARGET)

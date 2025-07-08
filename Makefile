CC := gcc
CFLAGS := -Wall -Wextra -O2


INCLUDE_DIRS := \
    -Iutils \
	-Isrc

LIBS := -llink_core -lutils_modules -lplatform_port -lmiddleware_implementation \
        -lm

SRC_DIR := src
UTILS_DIR := utils

SRC_FILES := $(wildcard $(SRC_DIR)/*.c)
UTILS_FILES := $(wildcard $(UTILS_DIR)/*.c)

SRC_OBJS := $(SRC_FILES:.c=.o)
UTILS_OBJS := $(UTILS_FILES:.c=.o)
OBJS := $(UTILS_OBJS) $(SRC_OBJS)

OUT := tuya_daemon

.PHONY: all clean build-sdk

all:$(OUT)

$(OUT): $(OBJS)
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -Wl,-rpath=lib -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

clean:
	rm -f $(SRC_DIR)/*.o $(UTILS_DIR)/*.o $(OUT)

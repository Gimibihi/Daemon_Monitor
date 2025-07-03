CC := gcc
CFLAGS := -Wall -Wextra -O2

SDK_DIR := /home/studentas/Desktop/tuya/tuya-iot-core-sdk

INCLUDE_DIRS := \
    -I$(SDK_DIR)/utils \
    -I$(SDK_DIR)/interface \
    -I$(SDK_DIR)/include \
    -I$(SDK_DIR)/examples/subdevice_basic_demo \
    -Ilib/src \
    -Iutils

LIB_DIRS := -L$(SDK_DIR)/build/lib -Llib
LIBS := -llink_core -lutils_modules -lplatform_port -lmiddleware_implementation \
        -lpthread -lssl -lcrypto -lm -lethdata

SRC_DIR := src
UTILS_DIR := utils
OBJ_DIR := obj

SRC_FILES := $(wildcard $(SRC_DIR)/*.c)
UTILS_FILES := $(wildcard $(UTILS_DIR)/*.c)

SRC_OBJS := $(SRC_FILES:.c=.o)
UTILS_OBJS := $(UTILS_FILES:.c=.o)
OBJS := $(UTILS_OBJS) $(SRC_OBJS)

OUT := tuya_daemon

.PHONY: all clean build-lib

all: build-lib $(OUT)

build-lib:
	$(MAKE) -C lib

$(OUT): $(OBJS)
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) $(LIB_DIRS) -Wl,-rpath=$(SDK_DIR)/build/lib -Wl,-rpath=lib -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

clean:
	$(MAKE) -C lib clean
	rm -f $(SRC_DIR)/*.o $(UTILS_DIR)/*.o $(OUT)

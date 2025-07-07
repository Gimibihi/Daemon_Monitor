CC := gcc
CFLAGS := -Wall -Wextra -O2

SDK_DIR := ./SDK/tuya-iot-core-sdk
SDK_BUILD_DIR := ./SDK/tuya-iot-core-sdk/build

INCLUDE_DIRS := \
    -I$(SDK_DIR)/utils \
    -I$(SDK_DIR)/interface \
    -I$(SDK_DIR)/include \
    -I$(SDK_DIR)/examples/subdevice_basic_demo \
    -Iutils

LIB_DIRS := -L$(SDK_DIR)/build/lib -Llib
LIBS := -llink_core -lutils_modules -lplatform_port -lmiddleware_implementation \
        -lpthread -lssl -lcrypto -lm

SRC_DIR := src
UTILS_DIR := utils
OBJ_DIR := obj

SRC_FILES := $(wildcard $(SRC_DIR)/*.c)
UTILS_FILES := $(wildcard $(UTILS_DIR)/*.c)

SRC_OBJS := $(SRC_FILES:.c=.o)
UTILS_OBJS := $(UTILS_FILES:.c=.o)
OBJS := $(UTILS_OBJS) $(SRC_OBJS)

OUT := tuya_daemon

.PHONY: all clean build-sdk

all: $(SDK_BUILD_DIR)/Makefile build-sdk $(OUT)

build-sdk:
	$(MAKE) -C $(SDK_BUILD_DIR)

$(SDK_BUILD_DIR)/Makefile:
	mkdir -p $(SDK_BUILD_DIR)
	cd $(SDK_BUILD_DIR) && cmake ..

$(OUT): $(OBJS)
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) $(LIB_DIRS) -Wl,-rpath=$(SDK_DIR)/build/lib -Wl,-rpath=lib -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDE_DIRS) -c $< -o $@

clean:
	rm -f $(SRC_DIR)/*.o $(UTILS_DIR)/*.o $(OUT)
	rm -rf $(SDK_BUILD_DIR)

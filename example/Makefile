SRC_DIR := src src2 
SRC_FILE := main.c 
INCLS := -Iinclude 
LDFLAGS := -L/usr/X11R6/lib 
LDLIBS := -lX11 

CC := cc
CFLAGS := -std=c11 -Wall -Wextra
BUILD := build
TARGET = test
SRCS := $(foreach d, $(SRC_DIR), $(shell find $(d) -name '*.c'))
SRCS += $(SRC_FILE)
OBJS := $(patsubst %.c, $(BUILD)/%.o, $(SRCS))
all : $(TARGET)
$(TARGET) : $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)
$(BUILD)/%.o : %.c | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLS) -c $< -o $@
$(BUILD):
	mkdir -p $@
clean:
	rm -rf $(BUILD) $(TARGET)
.PHONY: all clean

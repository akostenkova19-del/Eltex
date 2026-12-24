CURRENT = $(shell uname -r)
KDIR := /lib/modules/$(CURRENT)/build
PWD = $(shell pwd)

TARGET = netlink

obj-m := $(TARGET).o

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules
	$(CC) -Wall -Wextra -o user user.c
clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f user

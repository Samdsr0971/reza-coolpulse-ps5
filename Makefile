ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CFLAGS := -std=gnu17 -O2 -Wall -Wextra

all: CoolPulse.elf

CoolPulse.elf: main.c
	$(CC) $(CFLAGS) -o $@ main.c -lkernel_sys

clean:
	rm -f CoolPulse.elf

.PHONY: all clean

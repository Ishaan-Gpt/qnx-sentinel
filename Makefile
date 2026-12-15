CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
sentinel: src/main.c src/safety.c src/safety.h src/sentinel.h
	$(CC) $(CFLAGS) -o $@ src/main.c src/safety.c
# QNX 8.0 target (SDP 8.0, QEMU x86_64):
#   source ~/qnx800/qnxsdp-env.sh
#   make qnx
qnx:
	qcc -Vgcc_ntox86_64 -O2 -Wall -o sentinel-qnx src/main.c src/safety.c src/transport_qnx.c
clean:
	rm -f sentinel sentinel-qnx

CC = gcc
CFLAGS = -O2 -std=c11 -Wall -Wextra -Wpedantic

.PHONY: all tools
all: tools

tools: bin/ref_seq bin/compare_fields

bin/ref_seq: tools/ref_seq.c common/params.h common/host.h common/model.h
	mkdir -p bin
	$(CC) $(CFLAGS) $< -o $@

bin/compare_fields: tools/compare_fields.c common/params.h common/host.h
	mkdir -p bin
	$(CC) $(CFLAGS) $< -o $@ -lm

CFLAGS=-m32 -O1 -g -ffreestanding -fno-pic -no-pie -fno-stack-protector -fno-builtin -mno-sse -Wall -Wno-unused-function -Wno-unused-parameter -Wno-attributes
LDFLAGS=-m32 -nostdlib -static -no-pie -Wl,-Ttext-segment=0x08048000
BST=../../src
LIBSRC=$(filter-out $(BST)/bst_glob.c $(BST)/bst_tables.c $(wildcard $(BST)/bst_dict*.c) $(BST)/bst_data.c $(BST)/bst_synth.c $(BST)/bst_api.c,$(wildcard $(BST)/*.c))
.PHONY: all gen
default: all
gen:
	cd .. && python3 gentab.py ../src && python3 genglob.py && python3 genmap.py && python3 genthunks.py
LIBOBJ=$(patsubst $(BST)/%.c,hyb_%.o,$(LIBSRC))

all: ref refh
ref: start.o mini.o loader.o ref.o
	gcc $(LDFLAGS) -o $@ $^
refh: start.o mini.o loader.o refh.o hybrid_map.o thunks.o $(LIBOBJ) hybrid.ld
	gcc $(LDFLAGS) -o $@ start.o mini.o loader.o refh.o hybrid_map.o thunks.o $(LIBOBJ) hybrid.ld
refh.o: ref.c
	gcc $(CFLAGS) -DHYBRID -c $< -o $@
hyb_%.o: $(BST)/%.c $(wildcard $(BST)/*.h)
	gcc $(CFLAGS) -DBST_HYBRID -finstrument-functions -fno-builtin -Wno-unused-variable -c $< -o $@
%.o: %.c
	gcc $(CFLAGS) -c $< -o $@
%.o: %.S
	gcc -m32 -c $< -o $@
clean:
	rm -f *.o ref refh

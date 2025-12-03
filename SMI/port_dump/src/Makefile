APP = port_dump

SRCS-y := smi.c ioaccess.c sfp_trasr.c chip.c main.c

all: static
.PHONY: static
static: ../build/$(APP)
#	rm -rf ../build/$(APP)
#	cp -R build/$(APP) ./bin/

CFLAGS += -O3 -g
LDFLAGS =  -lm -lpthread

../build/$(APP): $(SRCS-y) Makefile | ../build
	$(CC) $(CFLAGS) $(SRCS-y) -o $@ $(LDFLAGS) 

build:
	@sudo mkdir -p $@
	

.PHONY: clean
clean:
	rm -rf ../build/$(APP) 

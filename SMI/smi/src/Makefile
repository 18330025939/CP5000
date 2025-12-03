

APP = mv_demo

SRCS-y := smi.c stats.c

all: static
.PHONY: static
static: build/$(APP)
#	rm -rf ./bin/$(APP)
	cp -R build/$(APP) ./bin/

CFLAGS += -O3 -g
LDFLAGS =  -lpthread

build/$(APP): $(SRCS-y) Makefile | build
	$(CC) $(CFLAGS) $(SRCS-y) -o $@ $(LDFLAGS) 

build:
	@sudo mkdir -p $@
	

.PHONY: clean
clean:
	rm -rf build/$(APP) bin/$(APP)

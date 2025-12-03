

APP = smbus_test

SRCS-y := smbus_mt.c


all: shared
.PHONY: shared static
shared: build/$(APP)-shared
	ln -sf $(APP)-shared build/$(APP)
	cp -r build/$(APP) ./bin/
static: build/$(APP)-static
	ln -sf $(APP)-static build/$(APP)
	cp -r build/$(APP) ./bin/

CFLAGS += -O3 -g
LDFLAGS_SHARED =  -lpthread
LDFLAGS_STATIC = -Wl, -Bstatic --static  -lpthread

build/$(APP)-shared: $(SRCS-y) Makefile | build
	$(CC) $(CFLAGS) $(SRCS-y) -o $@ $(LDFLAGS) $(LDFLAGS_SHARED)
build/$(APP)-static: $(SRCS-y) Makefile | build
	$(CC) $(CFLAGS) $(SRCS-y) -o $@ $(LDFLAGS) $(LDFLAGS_STATIC)

build:
	@mkdir -p $@
	

.PHONY: clean
clean:
	rm -rf build/$(APP) build/$(APP)-shared build/$(APP)-static
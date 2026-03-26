BUILDDIR = ../build/tuyad
BINDIR = ../bin
CFLAGS += -Wall -Wextra -pedantic 
CPPFLAGS +=  -I../include
LDFLAGS += -llink_core -lmiddleware_implementation -lplatform_port -lutils_modules -largp -lblobmsg_json -lubox -lubus -lcjson
BIN = $(BINDIR)/tuyad
SRCS = $(wildcard *.c)
OBJS = $(SRCS:%.c=../build/tuyad/%.o)

.PHONY: clean all objects build

all: $(BUILDDIR) $(BIN)


$(BIN): $(OBJS)
	mkdir -p $(BUILDDIR)
	mkdir -p $(BINDIR)
	$(CC) -o $@ $^ $(LDFLAGS) $(CFLAGS)

build: $(BIN)

objects: $(OBJS)

$(BUILDDIR)/%.o: %.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -c -o $@ $^

clean:
	${RM} -rf $(BIN) $(BUILDDIR)

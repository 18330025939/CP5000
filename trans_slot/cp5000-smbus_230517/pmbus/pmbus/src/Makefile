
EXT=
RM=rm -rf
MV=mv
BASE_PATH=../

ifneq ($(DJGPP),)

EXT=.exe
RM=del
CP=copy
BIN_PATH=..\bin\

endif 

MAIN=pmbus
TARGET=$(MAIN)$(EXT)

all: $(TARGET)

$(TARGET): $(MAIN).o ioaccess.o
	-$(CC) -o $(TARGET) $(MAIN).o ioaccess.o
#	-$(MV) $(TARGET) $(BASE_PATH) 

$(MAIN).o: $(MAIN).c
	-$(CC) -c $^

ioaccess.o: ioaccess.c
	-$(CC) -c $^

clean:
	-$(RM) $(TARGET)
	-$(RM) $(MAIN).o
	-$(RM) ioaccess.o



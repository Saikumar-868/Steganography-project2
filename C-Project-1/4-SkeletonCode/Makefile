SRC := $(wildcard *.c)
OBJ := $(patsubst %.c,%.o,$(SRC))
TARGET := steganography.exe

all : $(TARGET)

$(TARGET) : $(OBJ)
	gcc -o $@ $(OBJ)

%.o : %.c $(wildcard *.h)
	gcc -c $< -o $@

clean :
	-del *.o $(TARGET)
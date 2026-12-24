CFLAGS = -Wall $(shell pkg-config --cflags gtk+-2.0 libglade-2.0 gmodule-export-2.0)
LIBS = $(shell pkg-config --libs gtk+-2.0 libglade-2.0 gmodule-export-2.0)

reservation: main.c reservation.c reservation.h
	gcc $(CFLAGS) main.c reservation.c -o reservation $(LIBS)

clean:
	rm -f reservation

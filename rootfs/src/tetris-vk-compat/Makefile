# Built on the phone (needs vulkan-headers): make && sudo make install
CFLAGS ?= -O2 -g
CFLAGS += -Wall -Wextra -fPIC -fvisibility=hidden
PREFIX ?= /opt/tetris-vk-compat

libvulkan.so.1: tetris-vk-compat.c
	$(CC) $(CFLAGS) -shared -Wl,-soname,libvulkan.so.1 -o $@ $< -ldl -lpthread

install: libvulkan.so.1
	install -Dm755 libvulkan.so.1 $(DESTDIR)$(PREFIX)/lib/libvulkan.so.1
	ln -sf libvulkan.so.1 $(DESTDIR)$(PREFIX)/lib/libvulkan.so

clean:
	rm -f libvulkan.so.1

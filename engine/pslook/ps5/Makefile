PS5_PAYLOAD_SDK ?=
ifeq ($(strip $(PS5_PAYLOAD_SDK)),)
$(error PS5_PAYLOAD_SDK is not set)
endif

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CPPFLAGS += -I$(PS5_PAYLOAD_SDK)/include -Ithird_party/nines/include
CFLAGS += -O2 -Wall -Wextra -fPIC -fPIE $(CPPFLAGS)
CXXFLAGS += -O2 -Wall -Wextra -std=c++20 -fPIC -fPIE $(CPPFLAGS)
LDLIBS += -lSceNotification -lkernel_sys -lpthread

.PHONY: all clean
all: pslook.elf

third_party/hde64/hde64.o: third_party/hde64/hde64.c third_party/hde64/hde64.h third_party/hde64/table64.h
	$(CC) $(CFLAGS) -c $< -o $@

pslook_shellui.o: pslook_shellui.cpp detour.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

detour.o: detour.cpp detour.h third_party/hde64/hde64.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

pslook_shellui.elf: pslook_shellui.o detour.o third_party/hde64/hde64.o
	$(CXX) -o $@ $^ $(LDLIBS)

pslook_daemon.o: pslook_daemon.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

pslook_runtime.o: pslook_runtime.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

pslook_injector.o: pslook_injector.c
	$(CC) $(CFLAGS) -c $< -o $@

third_party/nines/src/%.o: third_party/nines/src/%.c
	$(CC) $(CFLAGS) -Ithird_party/nines/include -c $< -o $@

embed_shellui.o: embed_shellui.S pslook_shellui.elf
	$(CC) $(CFLAGS) -c $< -o $@

pslook.elf: pslook_daemon.o pslook_runtime.o pslook_injector.o \
	third_party/nines/src/proc.o third_party/nines/src/pt.o \
	third_party/nines/src/elfldr.o third_party/nines/src/injector.o \
	third_party/nines/src/ucred.o embed_shellui.o
	$(CXX) -o $@ $^ $(LDLIBS)

clean:
	rm -f *.o third_party/hde64/*.o third_party/nines/src/*.o pslook.elf pslook_shellui.elf

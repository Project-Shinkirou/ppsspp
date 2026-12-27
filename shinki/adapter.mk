# From libretro/: make -f Makefile -f ../shinki/adapter.mk platform=windows_msvc2019_desktop_x64 TARGET=shinki_emu_ppsspp.dll
KIT ?= ../../CoreKit/Source
BRIDGE := $(KIT)/SDK/shinki-emu-libretro
SHINKI_FLAGS := -DNOMINMAX -I$(KIT)/FamilyApi/shinki-emu-abi/include -I$(BRIDGE)
# This .S is listed in SOURCES_C by upstream. The native recipe assembles
# it separately, so it must not be added as source text to the static archive.
ifneq ($(SHINKI_ENGINE_ONLY),)
OBJECTS := $(filter-out %/huf_decompress_amd64.S,$(OBJECTS))
endif
OBJECTS := $(filter-out %/HLE.o %/sceFont.o %/sceCcc.o %/sceKernelInterrupt.o,$(OBJECTS))
SHINKI_OBJECTS := shinki_HLE.o shinki_sceCcc.o shinki_sceKernelInterrupt.o shinki_font.o shinki_bridge.o shinki_producer.o
ifeq ($(SHINKI_ENGINE_ONLY),1)
SHINKI_OBJECTS := $(filter-out shinki_bridge.o shinki_producer.o,$(SHINKI_OBJECTS))
endif
OBJECTS += $(SHINKI_OBJECTS)
$(TARGET): $(SHINKI_OBJECTS)
shinki_bridge.o: $(BRIDGE)/bridge.cpp $(BRIDGE)/bridge.hpp $(BRIDGE)/vfs.hpp $(BRIDGE)/media.hpp $(BRIDGE)/tree.hpp $(BRIDGE)/caption_snapshot.hpp $(KIT)/FamilyApi/shinki-emu-abi/include/shinki_emu.h
	$(CXX) $(CXXFLAGS) $(SHINKI_FLAGS) -c $(OBJOUT)$@ $<
shinki_%.o: ../Core/HLE/%.cpp ../shinki/hle_observer.hpp
	$(CXX) $(CXXFLAGS) -DSHINKI_STRING_CAPTURE -c $(OBJOUT)$@ $<
shinki_font.o: ../Core/HLE/sceFont.cpp
	$(CXX) $(CXXFLAGS) -DSHINKI_FONT_CAPTURE -c $(OBJOUT)$@ $<
shinki_producer.o: ../shinki/producer.cpp ../shinki/hle_text.hpp ../shinki/hle_observer.hpp ../shinki/caption.hpp ../shinki/mirrored_text.hpp $(BRIDGE)/bridge.hpp
	$(CXX) $(CXXFLAGS) $(SHINKI_FLAGS) -c $(OBJOUT)$@ $<

ifeq ($(platform),emscripten)
OBJECTS := $(filter-out %/hwcaps.o,$(OBJECTS))
../ext/aemu_postoffice/server_cpp/native_socket_linux.o: CXXFLAGS += -D__linux__
../ext/aemu_postoffice/client/sock_impl_linux.o: CFLAGS += -D__linux__
endif

# Select Lua's built-in no-shell implementation only for the iOS OS library.
# Defining LUA_USE_IOS globally would also enable POSIX popen in liolib.
ifeq ($(platform),ios)
../ext/lua/loslib.o: CFLAGS += -DLUA_USE_IOS
endif

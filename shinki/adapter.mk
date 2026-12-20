# From libretro/: make -f Makefile -f ../shinki/adapter.mk platform=windows_msvc2019_desktop_x64 TARGET=shinki_emu_ppsspp.dll
KIT ?= ../../CoreKit/Source
BRIDGE := $(KIT)/SDK/shinki-emu-libretro
SHINKI_FLAGS := -DNOMINMAX -I$(KIT)/FamilyApi/shinki-emu-abi/include -I$(BRIDGE)
OBJECTS := $(filter-out %/sceFont.o,$(OBJECTS))
SHINKI_OBJECTS := shinki_font.o shinki_bridge.o shinki_producer.o
OBJECTS += $(SHINKI_OBJECTS)
$(TARGET): $(SHINKI_OBJECTS)
shinki_bridge.o: $(BRIDGE)/bridge.cpp $(BRIDGE)/bridge.hpp $(BRIDGE)/vfs.hpp $(BRIDGE)/caption_snapshot.hpp $(KIT)/FamilyApi/shinki-emu-abi/include/shinki_emu.h
	$(CXX) $(CXXFLAGS) $(SHINKI_FLAGS) -c $(OBJOUT)$@ $<
shinki_font.o: ../Core/HLE/sceFont.cpp
	$(CXX) $(CXXFLAGS) -DSHINKI_FONT_CAPTURE -c $(OBJOUT)$@ $<
shinki_producer.o: ../shinki/producer.cpp ../shinki/caption.hpp ../shinki/mirrored_text.hpp $(BRIDGE)/bridge.hpp
	$(CXX) $(CXXFLAGS) $(SHINKI_FLAGS) -c $(OBJOUT)$@ $<

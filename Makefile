DEVKITPRO ?= /opt/devkitpro

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

TARGET := SwitchGallery
VERSION := 0.4.1
BUILD := build
TESLA_REVISION := f766e9b607a05e9756843cbd62b3bfb98be1646c
TESLA_ARCHIVE := $(BUILD)/libtesla-$(TESLA_REVISION).tar.gz
TESLA_HEADER := $(BUILD)/libtesla-$(TESLA_REVISION)/include/tesla.hpp
JPEG_VERSION := 3.2.1
JPEG_SOURCE := $(BUILD)/libjpeg-turbo-$(JPEG_VERSION)
JPEG_ARCHIVE := $(JPEG_SOURCE).tar.gz
JPEG_BUILD := $(BUILD)/jpeg-switch
JPEG_LIBRARY := $(JPEG_BUILD)/libjpeg.a
LIBNX := $(DEVKITPRO)/libnx
TOOLCHAIN := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-
CXX := $(TOOLCHAIN)g++
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CPPFLAGS := -D__SWITCH__ -isystem $(LIBNX)/include -isystem $(dir $(TESLA_HEADER))
CPPFLAGS += -isystem $(JPEG_SOURCE)/src -isystem $(JPEG_BUILD)
CXXFLAGS := $(ARCH) -std=gnu++20 -Os -Wall -Wextra -Werror -fno-exceptions \
            -ffunction-sections -fdata-sections -flto
LDFLAGS := $(ARCH) -specs=$(LIBNX)/switch.specs \
           -flto -Wl,--gc-sections,-Map,$(BUILD)/$(TARGET).map

.PHONY: all clean package
all: $(TARGET).ovl

package: $(BUILD)/$(TARGET)-v$(VERSION).zip

$(BUILD)/$(TARGET)-v$(VERSION).zip: $(TARGET).ovl Makefile LICENSE
	mkdir -p $(BUILD)/sd/switch/.overlays $(BUILD)/sd/SwitchGallery-Licenses
	cp $< $(BUILD)/sd/switch/.overlays/
	cp LICENSE $(BUILD)/sd/SwitchGallery-Licenses/SwitchGallery.txt
	cp $(dir $(TESLA_HEADER))../LICENSE $(BUILD)/sd/SwitchGallery-Licenses/libtesla.txt
	cp $(JPEG_SOURCE)/LICENSE.md $(BUILD)/sd/SwitchGallery-Licenses/libjpeg-turbo.md
	cp $(JPEG_SOURCE)/README.ijg $(BUILD)/sd/SwitchGallery-Licenses/README.ijg
	$(RM) $@
	cd $(BUILD)/sd && zip -q -X ../$(notdir $@) switch/.overlays/$(TARGET).ovl SwitchGallery-Licenses/*

$(TARGET).ovl: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).nacp
	$(DEVKITPRO)/tools/bin/elf2nro $< $@ --nacp=$(BUILD)/$(TARGET).nacp

$(BUILD)/$(TARGET).elf: $(BUILD)/main.o $(BUILD)/album.o $(BUILD)/jpeg.o $(JPEG_LIBRARY)
	$(CXX) $(LDFLAGS) $^ -L$(LIBNX)/lib -lnx -o $@

$(BUILD)/$(TARGET).nacp: Makefile | $(BUILD)
	$(DEVKITPRO)/tools/bin/nacptool --create "Switch Gallery" "esoftacc" "$(VERSION)" $@

$(BUILD)/%.o: source/%.cpp Makefile | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/main.o: $(TESLA_HEADER)
$(BUILD)/jpeg.o: $(JPEG_LIBRARY)

$(TESLA_HEADER): $(TESLA_ARCHIVE) patches/tesla-fullscreen.patch
	tar -xzf $< -C $(BUILD)
	patch -d $(dir $@) -p0 < patches/tesla-fullscreen.patch
	touch $@

$(TESLA_ARCHIVE): | $(BUILD)
	curl --fail --location --silent --show-error \
		https://codeload.github.com/WerWolv/libtesla/tar.gz/$(TESLA_REVISION) -o $@
	echo '6b79ba9251ed3446d69b48ffc6d939d0e7b0451d514b9e10d9e14ee3bf86ac07  $@' | shasum -a 256 -c -

$(JPEG_LIBRARY): $(JPEG_SOURCE)/CMakeLists.txt Makefile
	cmake -S $(JPEG_SOURCE) -B $(JPEG_BUILD) -DCMAKE_SYSTEM_NAME=Generic \
		-DCMAKE_SYSTEM_PROCESSOR=aarch64 -DCMAKE_C_COMPILER="$(TOOLCHAIN)gcc" \
		-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_BUILD_TYPE=MinSizeRel \
		-DCMAKE_C_FLAGS="$(ARCH) -ffunction-sections -fdata-sections" -DENABLE_SHARED=OFF \
		-DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF -DWITH_TOOLS=OFF -DWITH_TESTS=OFF \
		-DWITH_ARITH_DEC=OFF -DWITH_ARITH_ENC=OFF -DWITH_JPEG8=OFF
	+cmake --build $(JPEG_BUILD) --target jpeg-static
	touch $@

$(JPEG_SOURCE)/CMakeLists.txt: $(JPEG_ARCHIVE)
	tar -xzf $< -C $(BUILD)
	touch $@

$(JPEG_ARCHIVE): | $(BUILD)
	curl --fail --location --silent --show-error \
		https://codeload.github.com/libjpeg-turbo/libjpeg-turbo/tar.gz/refs/tags/$(JPEG_VERSION) -o $@
	echo '6f5819c51649bce2571a23b1b0cd41eae2f57fc3f8908c7ec9e7047efb65ca13  $@' | shasum -a 256 -c -

$(BUILD):
	mkdir -p $@

clean:
	$(RM) $(BUILD)/*.o $(BUILD)/*.d $(BUILD)/*.elf $(BUILD)/*.map $(BUILD)/*.nacp \
		$(BUILD)/$(TARGET)-v$(VERSION).zip \
		$(BUILD)/sd/switch/.overlays/$(TARGET).ovl $(TARGET).ovl

-include $(BUILD)/main.d $(BUILD)/album.d $(BUILD)/jpeg.d

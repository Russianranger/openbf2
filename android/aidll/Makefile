# Build the AI plug-in from the same engine revision and libc++ ABI as the Android client.
MAKEFILE_PATH := $(abspath $(lastword $(MAKEFILE_LIST)))
COMPONENT_DIR := $(dir $(MAKEFILE_PATH))
SOURCE_ROOT ?= $(abspath $(COMPONENT_DIR)/../..)
TEST_ROOT ?= $(SOURCE_ROOT)
OUT ?= $(CURDIR)/build/android-aidll
ANDROID_API ?= 28
HOST_TAG ?= linux-x86_64
TOOLCHAIN := $(ANDROID_NDK_HOME)/toolchains/llvm/prebuilt/$(HOST_TAG)/bin
CXX := $(TOOLCHAIN)/aarch64-linux-android$(ANDROID_API)-clang++
BF2 := $(SOURCE_ROOT)/Code/BF2
MANIFEST := $(SOURCE_ROOT)/Code/Build/aidll_sources.txt
SOURCES := $(shell sed -E '/^[[:space:]]*(#|$$)/d' $(MANIFEST))
OBJECTS := $(SOURCES:%.cpp=$(OUT)/%.o)
EXPORTS := $(SOURCE_ROOT)/Code/AidllAbi/aidll-posix.map
COMMON_FLAGS := -std=gnu++14 -O1 -DNDEBUG -fPIC -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -ffp-contract=off -fno-omit-frame-pointer -fms-extensions -Wno-narrowing -Wno-unknown-pragmas -Wno-multichar -Wno-deprecated-declarations -Wno-writable-strings
COMMON_FLAGS += -DBF2_PLATFORM_POSIX -include$(BF2)/Core/BuildConfig.h -include$(BF2)/Core/PlatformCompat.h
COMMON_FLAGS += -I$(BF2) -I$(BF2)/External/python-embedded/linux -I$(BF2)/External/python-embedded/py-src-2.3.4/Include

FLAGS := $(COMMON_FLAGS) -DDEDICATED=1 -DBF2_IMAGE_AIDLL=1

.PHONY: all
all: $(OUT)/libaidll.so

$(OUT)/libaidll.so: $(OBJECTS) $(EXPORTS) $(MANIFEST)
	$(CXX) -shared $(OBJECTS) -Wl,--no-undefined -Wl,--version-script=$(EXPORTS) -Wl,-soname,libaidll.so -Wl,-z,max-page-size=16384 -o $@

$(OUT)/%.o: $(BF2)/%.cpp $(MAKEFILE_PATH)
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

.PHONY: loader-check
loader-check: $(OUT)/aidll-loader $(OUT)/libaidll.so

# Runs actual navigation code against a small synthetic mesh. Execute with an ARM64
# Android runtime; this target is not a host simulation or a gameplay acceptance test.
.PHONY: nav-recycling-check
nav-recycling-check: $(OUT)/nav-recycling-check

$(OUT)/nav-recycling-check: $(TEST_ROOT)/Code/Tests/aidll/nav_recycling_runtime.cpp $(OBJECTS)
	$(CXX) $(FLAGS) -UNDEBUG -I$(BF2) $< $(OBJECTS) -Wl,-z,max-page-size=16384 -o $@

# Reuse exactly the AI objects linked by the isolated Project Reality build.
# The object list comes from the link edge so stale objects cannot leak in.
.PHONY: pr-nav-check
pr-nav-check:
	test -n "$(PR_WORK)" && test -f "$(PR_WORK)/out/android/engine-pr/build.ninja"
	mkdir -p "$(OUT)"
	cd "$(PR_WORK)/out/android/engine-pr" && \
	objects="$$(ninja -t commands bf2_aidll | tail -1 | tr ' ' '\n' | grep '^CMakeFiles/bf2_aidll\.dir/.*\.o$$')" && \
	$(CXX) $(filter-out -include% -I%,$(FLAGS)) -UNDEBUG -DBF2_PROJECT_REALITY=1 -DBF2_GFX_GLES=1 -DBF2_NATIVE_X87=1 \
	    -include ../../../engine/Code/BF2/Core/BuildConfig.h -include ../../../engine/Code/BF2/Core/PlatformCompat.h \
	    -I../../../engine/Code/BF2 -I../../../android/compat -I../../../project-reality \
	    -I../../../project-reality/python27/android -I../../../project-reality/python27 \
	    -I../../../deps/python27/Python-2.7.18/Include \
	    "$(abspath $(TEST_ROOT))/Code/Tests/aidll/nav_recycling_runtime.cpp" $$objects \
	    -Wl,-z,max-page-size=16384 -o "$(abspath $(OUT))/pr-nav-check"

$(OUT)/aidll-loader: $(SOURCE_ROOT)/Code/Tests/aidll/posix_loader.cpp $(BF2)/Core/PluginDll.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $^ -Wl,-z,max-page-size=16384 -ldl -o $@

# ENGINE_DIR must contain the integration build's libmain.so. The test uses that
# actual client's registry and console, with the shared Android libc++ runtime.
.PHONY: client-handshake
client-handshake: $(OUT)/client-aidll-handshake $(OUT)/libaidll.so

$(OUT)/client-aidll-handshake: $(COMPONENT_DIR)/host_handshake.cpp $(ENGINE_DIR)/libmain.so
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -DDEDICATED=0 -I$(BF2) $< -L$(ENGINE_DIR) -lmain -Wl,--allow-shlib-undefined -ldl -o $@

# Requires SOURCE_ROOT to point to the pinned Android engine.
.PHONY: cluster-check
cluster-check: $(OUT)/cluster-check

$(OUT)/cluster-check: $(COMPONENT_DIR)/cluster_check.cpp $(OBJECTS)
	$(CXX) $(FLAGS) -UNDEBUG $< $(OBJECTS) -Wl,-z,max-page-size=16384 -o $@

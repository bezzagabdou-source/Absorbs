CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic -ISource/ElBahdjaCore/Public
LDFLAGS  ?= -lm

BUILD_DIR := build
CORE_SRCS := \
	Source/ElBahdjaCore/Private/AlgiersWorldData.cpp \
	Source/ElBahdjaCore/Private/VehiclePhysics.cpp \
	Source/ElBahdjaCore/Private/CharacterMechanics.cpp \
	Source/ElBahdjaCore/Private/TrafficSimulation.cpp \
	Source/ElBahdjaCore/Private/AlgerianAudioBank.cpp \
	Source/ElBahdjaCore/Private/RenderDevice.cpp

CORE_OBJS := $(patsubst Source/ElBahdjaCore/Private/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))
CORE_LIB  := $(BUILD_DIR)/libElBahdjaCore.a

ASSET_FORGE      := $(BUILD_DIR)/AssetForge
AUDIO_SYNTH      := $(BUILD_DIR)/AudioSynth
PREVIEW_RENDERER := $(BUILD_DIR)/PreviewRenderer
WORLD_VALIDATOR  := $(BUILD_DIR)/WorldValidator
TEST_CORE        := $(BUILD_DIR)/test_core
TEST_HUMANSKIN   := $(BUILD_DIR)/test_humanskin
TEST_SECURITY    := $(BUILD_DIR)/test_security
TEST_RENDER      := $(BUILD_DIR)/test_renderdevice
TEST_TIERS       := $(BUILD_DIR)/test_quality_tiers

.PHONY: all core tools test validate assets audio renders pbr clean

all: core tools test

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: Source/ElBahdjaCore/Private/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

core: $(CORE_LIB)

$(CORE_LIB): $(CORE_OBJS)
	ar rcs $@ $^

tools: $(ASSET_FORGE) $(AUDIO_SYNTH) $(PREVIEW_RENDERER) $(WORLD_VALIDATOR)

$(WORLD_VALIDATOR): Tools/WorldValidator/main.cpp Source/ElBahdjaCore/Public/PedestrianAI.h Source/ElBahdjaCore/Public/MissionSystem.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tools/WorldValidator/main.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(ASSET_FORGE): Tools/AssetForge/main.cpp Tools/AssetForge/GlbWriter.h Tools/AssetForge/MeshBuilder.h Tools/AssetForge/AlgiersBuilders.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) -ITools/AssetForge Tools/AssetForge/main.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(AUDIO_SYNTH): Tools/AudioSynth/main.cpp $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tools/AudioSynth/main.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(PREVIEW_RENDERER): Tools/PreviewRenderer/main.cpp Tools/AssetForge/MeshBuilder.h Tools/AssetForge/AlgiersBuilders.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) -ITools/AssetForge Tools/PreviewRenderer/main.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(TEST_CORE): Tests/test_core.cpp Source/ElBahdjaCore/Public/AchievementSystem.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tests/test_core.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(TEST_HUMANSKIN): Tests/test_humanskin.cpp Source/ElBahdjaCore/Public/HumanSkin.h Source/ElBahdjaCore/Public/PedestrianAI.h Source/ElBahdjaCore/Public/MissionSystem.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tests/test_humanskin.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(TEST_SECURITY): Tests/test_security.cpp Source/ElBahdjaCore/Public/AntiCheatCrypto.h Source/ElBahdjaCore/Public/DzairShield.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tests/test_security.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(TEST_RENDER): Tests/test_renderdevice.cpp Source/ElBahdjaCore/Public/RenderDevice.h $(CORE_LIB)
	$(CXX) $(CXXFLAGS) Tests/test_renderdevice.cpp $(CORE_LIB) -o $@ $(LDFLAGS)

$(TEST_TIERS): Tests/test_quality_tiers.cpp Android/app/src/main/cpp/GraphicsConfig.h
	$(CXX) $(CXXFLAGS) -I Android/app/src/main/cpp Tests/test_quality_tiers.cpp -o $@ $(LDFLAGS)

validate: $(WORLD_VALIDATOR)
	./$(WORLD_VALIDATOR)

test: $(TEST_CORE) $(TEST_HUMANSKIN) $(TEST_SECURITY) $(TEST_RENDER) $(TEST_TIERS) $(WORLD_VALIDATOR)
	./$(TEST_CORE)
	./$(TEST_HUMANSKIN)
	./$(TEST_SECURITY)
	./$(TEST_RENDER)
	./$(TEST_TIERS)
	./$(WORLD_VALIDATOR)

assets: $(ASSET_FORGE)
	@mkdir -p Content/Models
	./$(ASSET_FORGE) Content/Models

audio: $(AUDIO_SYNTH)
	@mkdir -p Content/Audio
	./$(AUDIO_SYNTH) Content/Audio

renders: $(PREVIEW_RENDERER)
	@mkdir -p Content/Renders
	./$(PREVIEW_RENDERER) Content/Renders

pbr:
	python3 Tools/generate_pbr_maps.py

pipeline: all assets audio renders pbr

clean:
	rm -rf $(BUILD_DIR)

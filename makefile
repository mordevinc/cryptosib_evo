CXX       := g++
CXXFLAGS  := -std=c++17 -Wall -Wextra -O2 -fPIC -Wno-unused-parameter
QT_CFLAGS := $(shell pkg-config --cflags Qt5Widgets Qt5SerialPort)
QT_LIBS   := $(shell pkg-config --libs Qt5Widgets Qt5SerialPort)

# ─── Botan (для Стрибога) ───
BOTAN_CFLAGS := $(shell pkg-config --cflags botan-2 2>/dev/null)
BOTAN_LIBS   := $(shell pkg-config --libs botan-2 2>/dev/null)

# Если pkg-config не нашёл botan-2, попробуем botan
ifeq ($(strip $(BOTAN_LIBS)),)
    BOTAN_CFLAGS := $(shell pkg-config --cflags botan 2>/dev/null)
    BOTAN_LIBS   := $(shell pkg-config --libs botan 2>/dev/null)
endif

$(info BOTAN_CFLAGS = $(BOTAN_CFLAGS))
$(info BOTAN_LIBS   = $(BOTAN_LIBS))

MOC := $(shell pkg-config --variable=host_bins Qt5Core)/moc
MOC := $(if $(wildcard $(MOC)),$(MOC),moc)

SRC_DIR   := src
BUILD_DIR := build
TARGET    := cryptosib

SOURCES := $(shell find $(SRC_DIR) -name '*.cpp')
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

MOC_HEADERS := $(shell grep -rl 'Q_OBJECT' $(SRC_DIR) --include='*.hpp' 2>/dev/null)
MOC_SOURCES := $(patsubst $(SRC_DIR)/%.hpp,$(BUILD_DIR)/moc/moc_%.cpp,$(MOC_HEADERS))
MOC_OBJECTS := $(MOC_SOURCES:.cpp=.o)

all: $(TARGET)

$(info MOC         = $(MOC))
$(info MOC_HEADERS = $(MOC_HEADERS))
$(info MOC_SOURCES = $(MOC_SOURCES))

$(TARGET): $(OBJECTS) $(MOC_OBJECTS)
	$(CXX) $^ -o $@ $(QT_LIBS) $(BOTAN_LIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) $(BOTAN_CFLAGS) -c $< -o $@

$(BUILD_DIR)/moc/moc_%.cpp: $(SRC_DIR)/%.hpp
	@mkdir -p $(dir $@)
	$(MOC) $(QT_CFLAGS) $< -o $@

$(BUILD_DIR)/moc/%.o: $(BUILD_DIR)/moc/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(QT_CFLAGS) $(BOTAN_CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

run: all
	./$(TARGET)

.PHONY: all clean run
# Tests de la logica del firmware en el PC (sin placa).
#   make        -> compila y ejecuta
#   make FILTER=evolve  -> solo los tests cuyo nombre contenga "evolve"
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-parameter \
            -fno-omit-frame-pointer
LDFLAGS  ?= -lz
SRC_DIR  := ..
BUILD    := build
BIN      := $(BUILD)/tamapoke_tests

SOURCES := main.cpp shim/shim.cpp test_pet.cpp test_dex.cpp test_i18n.cpp test_blit.cpp test_batcurve.cpp test_power.cpp \
           test_chess.cpp test_shake.cpp test_steps.cpp test_sport.cpp test_gym.cpp test_fun.cpp test_wifipick.cpp test_weather.cpp test_holiday.cpp test_stackchan.cpp test_walltime.cpp test_link.cpp test_friend.cpp test_mail.cpp test_guest.cpp test_voice.cpp test_yard.cpp test_eggspot.cpp test_persona.cpp test_egg.cpp test_blobsafe.cpp test_mailbox.cpp $(SRC_DIR)/blobsafe.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp $(SRC_DIR)/chess.cpp \
           $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp $(SRC_DIR)/linkproto.cpp $(SRC_DIR)/friendmsg.cpp $(SRC_DIR)/mail.cpp $(SRC_DIR)/guest.cpp $(SRC_DIR)/persona.cpp
SOURCES += test_rel.cpp $(SRC_DIR)/rel.cpp test_duo.cpp test_duo_script.cpp test_duo_set_a.cpp test_duo_set_c.cpp $(SRC_DIR)/duo.cpp test_travel.cpp $(SRC_DIR)/travel.cpp test_tripbook2.cpp test_tripui.cpp $(SRC_DIR)/tripsave.cpp test_linksave.cpp test_backup.cpp test_places.cpp $(SRC_DIR)/places.cpp test_mapbook.cpp $(SRC_DIR)/mapbook.cpp
SOURCES += test_sdbench.cpp test_hud.cpp
SOURCES += shim/sd.cpp test_tripfile.cpp $(SRC_DIR)/tripfile.cpp test_sdmon.cpp $(SRC_DIR)/sdmon.cpp
SOURCES += test_tripdata.cpp $(SRC_DIR)/tripdata.cpp test_mapbookui.cpp test_tripwait.cpp $(SRC_DIR)/cardwait.cpp

# ArduinoJson (solo cabeceras): la libreria que instala arduino-cli
ARDUINOJSON ?= $(firstword $(wildcard $(HOME)/Documents/Arduino/libraries/ArduinoJson/src \
                                      $(HOME)/Arduino/libraries/ArduinoJson/src))

.PHONY: all run clean asan
all: run

# las cabeceras del firmware tambien: dex.h es generado y sin ellas el binario
# de tests se quedaba viejo al regenerarlo
HEADERS := $(wildcard $(SRC_DIR)/*.h)

$(BIN): $(SOURCES) $(HEADERS) ../tools/difficulty_sim.cpp framework.h $(wildcard shim/*.h) trip_fixture.h trip_card.h ../mailbox.cpp ../travel_ui.ino ../mapbook_ui.ino ../text.ino ../link.cpp ../backup.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $@ $(SOURCES) $(LDFLAGS)

run: $(BIN)
	@./$(BIN) $(FILTER)

# misma suite bajo AddressSanitizer + UBSan: caza desbordes e indices malos
asan: CXXFLAGS += -fsanitize=address,undefined -fno-sanitize-recover=all
asan: BIN := $(BUILD)/tamapoke_tests_asan
asan:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $(BUILD)/tamapoke_tests_asan $(SOURCES) $(LDFLAGS)
	@./$(BUILD)/tamapoke_tests_asan $(FILTER)

clean:
	rm -rf $(BUILD)

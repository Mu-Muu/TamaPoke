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
           test_chess.cpp test_shake.cpp test_steps.cpp test_sport.cpp test_gym.cpp test_fun.cpp test_wifipick.cpp test_weather.cpp test_holiday.cpp test_stackchan.cpp test_walltime.cpp test_link.cpp test_friend.cpp test_mail.cpp test_guest.cpp test_voice.cpp test_voicemsg.cpp $(SRC_DIR)/voicemsg.cpp test_yard.cpp test_eggspot.cpp test_persona.cpp test_egg.cpp test_blobsafe.cpp test_mailbox.cpp test_fuzz.cpp test_fuzz_save.cpp test_fuzz_files.cpp test_fuzz_mail.cpp test_fuzz_trade.cpp test_fastcanvas.cpp $(SRC_DIR)/blobsafe.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp $(SRC_DIR)/chess.cpp \
           $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp $(SRC_DIR)/linkproto.cpp $(SRC_DIR)/friendmsg.cpp $(SRC_DIR)/mail.cpp $(SRC_DIR)/guest.cpp $(SRC_DIR)/persona.cpp
SOURCES += test_rel.cpp $(SRC_DIR)/rel.cpp test_duo.cpp test_duo_script.cpp test_duo_set_a.cpp test_duo_set_c.cpp $(SRC_DIR)/duo.cpp test_travel.cpp $(SRC_DIR)/travel.cpp test_tripbook2.cpp test_tripui.cpp $(SRC_DIR)/tripsave.cpp test_linksave.cpp test_backup.cpp test_places.cpp $(SRC_DIR)/places.cpp test_mapbook.cpp $(SRC_DIR)/mapbook.cpp
SOURCES += test_sdbench.cpp test_hud.cpp
SOURCES += shim/sd.cpp test_tripfile.cpp $(SRC_DIR)/tripfile.cpp test_sdmon.cpp $(SRC_DIR)/sdmon.cpp
SOURCES += test_tripdata.cpp $(SRC_DIR)/tripdata.cpp test_mapbookui.cpp test_tripwait.cpp $(SRC_DIR)/cardwait.cpp
SOURCES += test_rules.cpp test_audio.cpp test_playtimer.cpp $(SRC_DIR)/playtimer.cpp

# ArduinoJson (solo cabeceras): la libreria que instala arduino-cli
ARDUINOJSON ?= $(firstword $(wildcard $(HOME)/Documents/Arduino/libraries/ArduinoJson/src \
                                      $(HOME)/Arduino/libraries/ArduinoJson/src))

.PHONY: all run build clean asan
all: run

# las cabeceras del firmware tambien: dex.h es generado y sin ellas el binario
# de tests se quedaba viejo al regenerarlo
# cada fichero por su lado, varios a la vez, y solo lo que cambia (-MMD: lo que incluye cada uno, tambien .ino y .cpp)
JOBS ?= 4
OBJS = $(addprefix $(OBJ)/,$(notdir $(SOURCES:.cpp=.o)))
OBJ := $(BUILD)/obj
VPATH := $(sort $(dir $(SOURCES)))

$(OBJ)/%.o: %.cpp Makefile
	@mkdir -p $(OBJ)
	@$(CXX) $(CXXFLAGS) -DSIN_CONFIG_PRIVADA -MMD -MP -I shim -I $(ARDUINOJSON) -c -o $@ $<

$(BIN): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDFLAGS)

-include $(OBJS:.o=.d)

build: $(BIN)

run:
	@$(MAKE) --no-print-directory -j$(JOBS) build
	@$(if $(FILTER),./$(BIN) $(FILTER),./run_parts.sh ./$(BIN))

# misma suite bajo AddressSanitizer + UBSan: caza desbordes e indices malos
asan:
	@$(MAKE) --no-print-directory run BIN=$(BUILD)/tamapoke_tests_asan OBJ=$(BUILD)/obj_asan \
	  CXXFLAGS="$(CXXFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all"

clean:
	rm -rf $(BUILD) whole/build

# El juego entero: el sketch de verdad con la placa de mentira (whole/). Pide las librerias de la pantalla y de las letras
ARDUINO_LIBS ?= $(firstword $(wildcard $(HOME)/Documents/Arduino/libraries $(HOME)/Arduino/libraries))
GFX := $(firstword $(wildcard $(ARDUINO_LIBS)/GFX_Library_for_Arduino/src))
WB := whole/build
WOBJ := $(WB)/obj
WBIN := $(WB)/tamapoke_whole
# char sin signo, como en la placa; los avisos de las librerias no son nuestros
WFLAGS := -funsigned-char -DSIN_CONFIG_PRIVADA -DSDCARD_DIR='"$(abspath $(SRC_DIR))/tools/sdcard"' \
          -DMAPS_FILE='"$(abspath $(SRC_DIR))/web/firmware/places.bin"' -I whole/shim -I shim -I . -I $(SRC_DIR) \
          -I $(ARDUINOJSON) -isystem $(GFX) -isystem $(ARDUINO_LIBS)/U8g2/src -Wno-unused-function -Wno-unused-variable
WSRC := main.cpp shim/shim.cpp shim/sd.cpp $(wildcard whole/*.cpp) $(filter-out $(SRC_DIR)/audio.cpp,$(wildcard $(SRC_DIR)/*.cpp)) \
        $(addprefix $(GFX)/,Arduino_G.cpp Arduino_GFX.cpp Arduino_TFT.cpp Arduino_OLED.cpp Arduino_DataBus.cpp canvas/Arduino_Canvas.cpp display/Arduino_CO5300.cpp)
WOBJS = $(addprefix $(WOBJ)/,$(notdir $(WSRC:.cpp=.o)))
vpath %.cpp whole $(GFX) $(GFX)/canvas $(GFX)/display

$(WB)/sketch.cpp: whole/join.py $(wildcard $(SRC_DIR)/*.ino)
	@mkdir -p $(WB)
	@python3 whole/join.py $(SRC_DIR) $@ $(JOINFLAGS)
	@touch $@
$(WOBJ)/whole.o: $(WB)/sketch.cpp
# (lo que haga la libreria con sus enteros no es cosa nuestra)
$(WOBJ)/%.o: %.cpp Makefile
	@mkdir -p $(WOBJ)
	@$(CXX) $(CXXFLAGS) $(if $(filter Arduino_%,$*),-fno-sanitize=undefined) $(WFLAGS) -MMD -MP -c -o $@ $<
$(WBIN): $(WOBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(WOBJS) $(LDFLAGS) -lpthread
-include $(WOBJS:.o=.d)
.PHONY: whole whole-build whole-asan
whole-build: $(WBIN)
whole:
	@$(MAKE) --no-print-directory -j$(JOBS) whole-build
	@$(if $(FILTER),./$(WBIN) $(FILTER),./run_parts.sh ./$(WBIN))
whole-asan:
	@$(MAKE) --no-print-directory whole WBIN=$(WB)/tamapoke_whole_asan WOBJ=$(WB)/obj_asan \
	  CXXFLAGS="$(CXXFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all"

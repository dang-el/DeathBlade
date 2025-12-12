# to compile and run one command type:
# make run

# define which compiler to use
CXX := g++
OUTPUT := sfmlgame

# Windows compiler / linker flags
ifeq ($(OS), Windows_NT)
SFML_DIR := C:/Users/odang/OneDrive/Desktop/Carthage/GameEngineProgramming/Course_Project/DeathBlade/SFML-2.6.2
CXX_FLAGS := -std=c++14 -Wno-unused-result -Wno-deprecated-declarations
INCLUDES := -I ./src -I ./src/imgui -I$(SFML_DIR)/include
LDFLAGS := -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -L$(SFML_DIR)/lib -lopengl32 -lwinmm -lgdi32
endif

# the source files for the ecs game engine
SRC_FILES := $(wildcard src/*.cpp src/imgui/*.cpp)
OBJ_FILES := $(SRC_FILES:.cpp=.o)

# Include dependency files
DEP_FILES := $(SRC_FILES:.cpp=.d)
-include $(DEP_FILES)

# all of these targets will be made if you just type make
all: $(OUTPUT)
# define the main executable requirements / command
$(OUTPUT): $(OBJ_FILES) Makefile
	$(CXX) $(OBJ_FILES) $(LDFLAGS) -o ./bin/$@

# specifies how the object files are compiled from cpp files
.cpp.o:
	$(CXX) -MMD -MP -c $(CXX_FLAGS) $(INCLUDES) $< -o $@

# typing 'make clean' will remove all intermediate build files
# typing 'make clean' will remove all intermediate build files
# typing 'make clean' will remove all intermediate build files
clean:
	powershell -Command "Remove-Item -Force src/*.o, src/*.d, src/imgui/*.o, src/imgui/*.d -ErrorAction SilentlyContinue; Remove-Item -Force bin/sfmlgame.exe -ErrorAction SilentlyContinue"

# typing 'make run' will compile and run the program
run: $(OUTPUT)
	cd bin && ./$(OUTPUT).exe
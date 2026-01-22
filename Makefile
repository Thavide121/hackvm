# Compilatore
CXX = g++
CXXFLAGS = -Iinclude -std=c++17

# Librerie (qui non ce ne sono)
LDFLAGS = 

# Cartelle
SRCDIR = src
OBJDIR = build
BINDIR = bin

# Trova tutti i file .cpp in src/
SRC = $(wildcard $(SRCDIR)/*.cpp)

# Genera il corrispondente .o in build/
OBJ = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRC))

# Eseguibile finale
TARGET = $(BINDIR)/hackvm.exe

# Regola principale
all: $(TARGET)

# Link finale
$(TARGET): $(OBJ) | $(BINDIR)
	$(CXX) $(OBJ) $(LDFLAGS) -o $(TARGET)

# Compilazione .cpp -> .o
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Creazione cartelle se non esistono
$(OBJDIR):
	mkdir $(OBJDIR)

$(BINDIR):
	mkdir $(BINDIR)

# Pulizia
clean:
	del /Q build\*.o
	del /Q bin\hackvm.exe
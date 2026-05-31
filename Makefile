#---------------------------------------------------------------------------------
# Proyecto GBA mínimo con devkitARM + libtonc
#---------------------------------------------------------------------------------

.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO no está definido.")
endif

ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM no está definido.")
endif

# Asegura que las herramientas del toolchain estén en PATH
export PATH := $(DEVKITARM)/bin:$(PATH)

# Toolchain
PREFIX          := arm-none-eabi-
export CC       := $(PREFIX)gcc
export CXX      := $(PREFIX)g++
export AS       := $(PREFIX)as
export AR       := $(PREFIX)ar
export NM       := $(PREFIX)nm
export OBJCOPY  := $(PREFIX)objcopy
export LD       := $(PREFIX)gcc

include $(DEVKITARM)/gba_rules

#---------------------------------------------------------------------------------
# Configuración del proyecto
#---------------------------------------------------------------------------------

TARGET      := test
BUILD       := build
SOURCES     := src
DATA        :=
INCLUDES    := include

ARCH        := -mthumb -mthumb-interwork

CFLAGS      := -g -Wall -O2 $(ARCH) -fno-strict-aliasing
CXXFLAGS    := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS     := $(ARCH)
LDFLAGS     := -g $(ARCH) -specs=gba.specs

LIBS        := -ltonc
LIBDIRS     := -L$(DEVKITPRO)/libtonc/lib

#---------------------------------------------------------------------------------
# Build desde la raíz del proyecto
#---------------------------------------------------------------------------------

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT    := $(CURDIR)/$(TARGET)
export VPATH     := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                    $(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR   := $(CURDIR)/$(BUILD)

CFILES          := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES        := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES          := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES        := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

export OFILES_BIN     := $(addsuffix .o,$(BINFILES))
export OFILES_SOURCES := $(CFILES:.c=.o) $(CPPFILES:.cpp=.o) $(SFILES:.s=.o)
export OFILES         := $(OFILES_BIN) $(OFILES_SOURCES)

export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                   -I$(CURDIR)/$(BUILD) \
                   -I$(DEVKITPRO)/libtonc/include

export LIBPATHS := $(LIBDIRS)

.PHONY: all clean run

all: $(BUILD)

$(BUILD):
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo Limpiando...
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).gba $(TARGET).map

run: all
	@"C:/Program Files/mGBA/mGBA.exe" $(TARGET).gba

#---------------------------------------------------------------------------------
# Build dentro de /build
#---------------------------------------------------------------------------------

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).gba: $(OUTPUT).elf
	@echo Generando ROM...
	@$(OBJCOPY) -O binary $(OUTPUT).elf $(OUTPUT).gba
	@gbafix $(OUTPUT).gba > /dev/null

$(OUTPUT).elf: $(OFILES)
	@echo linking cartridge
	@$(LD) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $(OUTPUT).elf
	@$(NM) -n $(OUTPUT).elf > $(OUTPUT).map

%.o: %.c
	@echo Compiling $(notdir $<)
	@$(CC) -MMD -MP -MF $(@:.o=.d) $(CFLAGS) $(INCLUDE) -c $< -o $@

%.o: %.cpp
	@echo Compiling $(notdir $<)
	@$(CXX) -MMD -MP -MF $(@:.o=.d) $(CXXFLAGS) $(INCLUDE) -c $< -o $@

%.o: %.s
	@echo Assembling $(notdir $<)
	@$(CC) -MMD -MP -MF $(@:.o=.d) $(ASFLAGS) $(INCLUDE) -c $< -o $@

-include $(DEPENDS)

endif
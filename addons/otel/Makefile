# USE_OTEL : enable the OpenTelemetry filter

OPENTELEMETRY_DEFINE    =
OPENTELEMETRY_CFLAGS    =
OPENTELEMETRY_LDFLAGS   =

#INCLUDE = -I/root/tracelibrary-cpp/include/tracelibrary

# Add debug mode if needed
ifneq ($(OPENTELEMETRY_DEBUG),)
OPENTELEMETRY_DEFINE    = -DDEBUG_OTEL
endif

# Include path for OpenTelemetry headers
OPENTELEMETRY_CFLAGS := $(OPENTELEMETRY_CFLAGS) -Iaddons/otel $(OPENTELEMETRY_DEFINE) 

# Add the filter object to the build
OPTIONS_OBJS += \
	addons/otel/flt_otel.o

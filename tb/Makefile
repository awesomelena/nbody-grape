T ?= sf_mul
SIM ?= verilator
TOPLEVEL_LANG = verilog

RTL      := $(abspath ../rtl)
VERILOG_SOURCES = \
	$(RTL)/pkg/nbody_formats_pkg.sv \
	$(RTL)/pkg/nbody_types_pkg.sv \
	$(RTL)/common/pipe_delay.sv \
	$(RTL)/common/mem_sdp.sv \
	$(wildcard $(RTL)/arith/*.sv) \
	$(wildcard $(RTL)/core/*.sv)

COCOTB_TOPLEVEL = $(T)
COCOTB_TEST_MODULES = test_$(T)
TOPLEVEL = $(T)
MODULE = test_$(T)

export PYTHONPATH := $(CURDIR)/common:$(CURDIR)/arith:$(CURDIR)/core:$(abspath ../model/python):$(PYTHONPATH)

EXTRA_ARGS += --x-assign unique --x-initial unique --assert -Wno-fatal
PLUSARGS += +verilator+seed+$(or $(SEED),1) +verilator+rand+reset+2
ifeq ($(WAVES),1)
EXTRA_ARGS += --trace-fst --trace-structs
endif

ifeq ($(filter clean,$(MAKECMDGOALS)),)
include $(shell cocotb-config --makefiles)/Makefile.sim
else
clean:
	rm -rf sim_build results.xml __pycache__ */__pycache__ *.fst
endif

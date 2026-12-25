T ?= sf_mul
SIM ?= verilator
TOPLEVEL_LANG = verilog
# separate folder for every module, so T can be changed without "make clean"
SIM_BUILD := sim_build/$(T)

RTL      := $(abspath ../rtl)
VERILOG_SOURCES = \
	$(RTL)/pkg/nbody_formats_pkg.sv \
	$(RTL)/pkg/nbody_types_pkg.sv \
	$(RTL)/common/pipe_delay.sv \
	$(RTL)/common/mem_sdp.sv \
	$(wildcard $(RTL)/arith/*.sv) \
	$(wildcard $(RTL)/core/*.sv)

# $readmemh looks for the table in the folder where simulation runs (tb/)
$(shell cp -f $(RTL)/arith/rsqrt_table.mem . 2>/dev/null)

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
	rm -rf sim_build results.xml __pycache__ */__pycache__ *.fst rsqrt_table.mem
endif

# make arith
ARITH := lzc fx2sf sf_mul sf_add sf2fx rsqrt
.PHONY: arith
arith:
	@fail=""; for t in $(ARITH); do \
	  rm -rf sim_build/$$t results.xml; \
	  if $(MAKE) T=$$t > sim_$$t.log 2>&1; then echo "  pass  $$t"; \
	  else echo "  fail  $$t   (look at tb/sim_$$t.log)"; fail="$$fail $$t"; fi; \
	done; test -z "$$fail"
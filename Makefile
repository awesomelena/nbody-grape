PY      ?= python3
VIVADO  ?= vivado
PERIOD  ?= 4.0
TOP     ?= sf_mul

.PHONY: all gen ref model test-model test-ref tb ooc clean

all: ref test-model

gen:
	$(PY) scripts/gen_formats.py config/formats.yaml
	$(PY) scripts/gen_rsqrt_table.py

model: gen
	$(MAKE) -C model

ref: model
	$(MAKE) -C ref

test-model: model
	$(MAKE) -C model test

# beginniing tests
test-ref: model
	$(MAKE) -C ref test

# make tb T=sf_mul  -> tb/arith/test_sf_mul.py nad rtl/arith/sf_mul.sv
tb: model
	$(MAKE) -C tb T=$(T)

# make ooc TOP=sf_mul PERIOD=4.0
ooc: gen
	$(VIVADO) -mode batch -nojournal -nolog -source fpga/ooc.tcl -tclargs $(TOP) $(PERIOD)

clean:
	$(MAKE) -C model clean
	$(MAKE) -C ref clean
	$(MAKE) -C tb clean
	$(MAKE) -C sw clean
	rm -rf fpga/ooc_* .Xil
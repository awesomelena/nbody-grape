PY ?= python3
VIVADO ?= vivado
PERIOD ?= 4.0
TOP ?= sf_mul

.PHONY: all gen ref model test-model tb ooc clean

all: ref test-model

gen:
	$(PY) scripts/gen_formats.py config/formats.yaml

model: gen
	$(MAKE) -C model

ref: model
	$(MAKE) -C ref

test-model: model
	$(MAKE) -C test-model

tb: model
	$(MAKE) -C tb T=$(T)

ooc: gen
	$(VIVADO) -mode batch -nojournal -nolog -source fpga/ooc.tcl -tclargs $(TOP) $(PERIOD)

clean:
	$(MAKE) -C model clean
	$(MAKE) -C ref clean
	$(MAKE) -C tb clean
	$(MAKE) -C sw clean
	rm -rf fpga/ooc_* .Xil
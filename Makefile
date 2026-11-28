# Build, tests and simulation of the public part of the project.
# `make all` runs everything CI runs and fails on the first failing step.
 
CC      ?= gcc
PYTHON  ?= python3
GHDL    ?= ghdl
BUILD   := build
INC     := -Ifirmware/include -Ifirmware/tests -Ifirmware/host
WARN    := -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow \
           -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Werror
FW_SRC  := $(wildcard firmware/src/*.c)
TEST_SRC:= $(wildcard firmware/tests/*.c)
GHDLFLAGS := --std=08 --workdir=$(BUILD)/hw
VHDL_RTL := hw/rtl/spi_master.vhd hw/rtl/poxi_regs.vhd
VHDL_SIM := hw/sim/spi_slave_model.vhd hw/sim/tb_spi_master.vhd hw/sim/tb_poxi_regs.vhd

.PHONY: all fw-test proto-lib hw-sim py-test lint zynq-check coverage sqi trace clean

all: fw-test hw-sim py-test lint zynq-check coverage sqi trace

# firmware unit tests with AddressSanitizer + UBSan
fw-test:
	mkdir -p $(BUILD)
	$(CC) -std=c99 -O1 -g $(WARN) -fsanitize=address,undefined -fno-sanitize-recover=all \
	  $(INC) $(FW_SRC) $(TEST_SRC) -lm -o $(BUILD)/fw_tests
	./$(BUILD)/fw_tests > $(BUILD)/fw_tests.log; s=$$?; tail -1 $(BUILD)/fw_tests.log; exit $$s

# the firmware's telemetry encoder as a library for the host tests
proto-lib:
	mkdir -p $(BUILD)
	$(CC) -std=c99 -O2 -fPIC -shared $(WARN) -Ifirmware/include -Ifirmware/host firmware/src/poxi_proto.c \
	  firmware/host/proto_shim.c -o $(BUILD)/libpoxi_proto.so

hw-sim:
	mkdir -p $(BUILD)/hw
	$(GHDL) -a $(GHDLFLAGS) $(VHDL_RTL) $(VHDL_SIM)
	$(GHDL) -r $(GHDLFLAGS) tb_spi_master > $(BUILD)/hw/tb_spi_master.log; s=$$?; tail -1 $(BUILD)/hw/tb_spi_master.log; exit $$s
	$(GHDL) -r $(GHDLFLAGS) tb_poxi_regs > $(BUILD)/hw/tb_poxi_regs.log; s=$$?; tail -1 $(BUILD)/hw/tb_poxi_regs.log; exit $$s
	$(PYTHON) hw/sim/mutation_check.py > $(BUILD)/hw/mutation.log; s=$$?; tail -1 $(BUILD)/hw/mutation.log; exit $$s

py-test: proto-lib
	$(PYTHON) -m pytest -q python/tests --junitxml=$(BUILD)/pytest.xml

lint:
	cppcheck --enable=warning,style,performance,portability --std=c99 --error-exitcode=1 \
	  --inline-suppr --quiet $(INC) firmware/src firmware/host firmware/port

# compile the Zynq glue against declaration-only BSP stubs (no link, no run)
zynq-check:
	$(CC) -std=c99 -fsyntax-only $(WARN) -Wno-missing-prototypes -Ifirmware/include \
	  -Ifirmware/port/zynq/bsp_stub firmware/port/zynq/main_zynq.c

# line/branch coverage of firmware/src from the C unit tests and the host protocol tests
COV     := $(BUILD)/cov
COV_FW  := $(patsubst firmware/src/%.c,$(COV)/%.o,$(FW_SRC))
COV_TST := $(patsubst firmware/tests/%.c,$(COV)/%.o,$(TEST_SRC))

$(COV)/%.o: firmware/src/%.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O0 -fPIC --coverage $(INC) -c $< -o $@
$(COV)/%.o: firmware/tests/%.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O0 -fPIC --coverage $(INC) -c $< -o $@
$(COV)/%.o: firmware/host/%.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O0 -fPIC --coverage $(INC) -c $< -o $@

coverage: $(COV_FW) $(COV_TST) $(COV)/proto_shim.o
	find $(COV) -name '*.gcda' -delete
	$(CC) --coverage $(COV_FW) $(COV_TST) -lm -o $(COV)/fw_tests_cov
	$(CC) --coverage -shared $(COV)/poxi_proto.o $(COV)/proto_shim.o -o $(COV)/libpoxi_proto_cov.so
	$(COV)/fw_tests_cov > /dev/null
	POXI_PROTO_LIB=$(COV)/libpoxi_proto_cov.so POXI_TRACE=$(COV)/py_trace.json \
	  $(PYTHON) -m pytest -q -p no:cacheprovider python/tests/test_protocol.py > $(COV)/pytest.log
	gcovr -r . --object-directory $(COV) --filter firmware/src/ \
	  --txt $(BUILD)/coverage.txt --json-summary $(BUILD)/coverage.json --print-summary

# ML signal-quality study from the published data set (data/)
sqi:
	$(PYTHON) python/scripts/sqi_experiment.py report

trace:
	$(PYTHON) tools/trace.py --public

clean:
	rm -rf $(BUILD)

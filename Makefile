.PHONY: all setup example template test

all: example template

setup:
	git submodule update --init --recursive
	sh scripts/apply-libdaisy-patch.sh

example:
	$(MAKE) -C examples/example_synth

template:
	$(MAKE) -C templates/blank_firmware

test:
	mkdir -p build
	$(CXX) -std=c++17 -Itests/host_stubs -Isdk/platform/daisy -Ithird_party/libDaisy/src tests/firmware_update_midi_test.cpp third_party/libDaisy/src/hid/midi_parser.cpp -o build/firmware_update_midi_test
	./build/firmware_update_midi_test

.PHONY: build run train test analyze study verify compare reference clean
build: ASMNIST.exe

ASMNIST.exe: $(wildcard src/asm/*.asm) src/gui.c src/cli.h $(wildcard src/*/*.h) lib/Irvine32.lib scripts/run-mac.sh
	@bash scripts/run-mac.sh build

run train test analyze study verify compare reference: ASMNIST.exe
	@bash scripts/run-mac.sh $@ $(if $(filter train,$@),$(SEED))

clean:
	rm -f ASMNIST.exe ASMNIST.pdb main.obj gui.obj

.PHONY: gui-test
gui-test: ASMNIST.exe
	@bash scripts/test-gui.sh

.PHONY: ctc-train ctc-test ctc-check
ctc-train ctc-test ctc-check: ASMNIST.exe
	@bash scripts/run-mac.sh $@ $(EPOCHS) $(if $(EPOCHS),$(SEED))

.PHONY: package
package: ASMNIST.exe
	python3 scripts/package.py

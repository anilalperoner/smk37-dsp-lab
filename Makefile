# smk37-dsp-lab
#   make              the lab: build/smk37-lab
#   make demos        every score in scores/ to build/wav/*.wav
#   make test         the demos, and each one checked: no NaN, nothing clipped
#   make cpu          each machine effect's cost against the voice, on this computer
# -ffp-contract=off: no fused multiply-add, as on the keyboard, so the samples match the device's
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror
CFLAGS += -std=c11 -D_DEFAULT_SOURCE -ffp-contract=off -Iengine -Ivendor
ENGINE := engine/yk.c engine/fx.c
SCORES := $(wildcard scores/*.txt)
WAVS := $(patsubst scores/%.txt,build/wav/%.wav,$(SCORES))

all: build/smk37-lab

build/smk37-lab: lab/lab.c $(ENGINE) engine/yk.h engine/fx.h vendor/fastmath.h
	@mkdir -p build
	$(CC) $(CFLAGS) lab/lab.c $(ENGINE) -o $@ -lm

build/cpu: tools/cpu.c $(ENGINE)
	@mkdir -p build
	$(CC) $(CFLAGS) tools/cpu.c $(ENGINE) -o $@ -lm

build/wav/%.wav: scores/%.txt build/smk37-lab
	@mkdir -p build/wav
	build/smk37-lab $< $@

demos: $(WAVS)

test: build/smk37-lab
	@mkdir -p build/wav
	@set -e; for s in $(SCORES); do build/smk37-lab $$s build/wav/$$(basename $$s .txt).wav; done; echo "all scores: no NaN, nothing clipped"

cpu: build/cpu
	build/cpu

clean:
	rm -rf build

.PHONY: all demos test cpu clean

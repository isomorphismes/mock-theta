FLAGS := -std=c11 -O2 -Wall -Wextra -Werror -pedantic
.PHONY: current comparison inputs
inputs:
	cd "$(FRAMES)" && sha256sum -c "$(CURDIR)/frames.sha256"

current: inputs
	cd "$(CORE)" && sha256sum -c "$(CURDIR)/current.sha256"
	test -x "$(ICK_HOST_CC)"
	"$(ICK_HOST_CC)" -fno-link-libatomic $(FLAGS) -I "$(CORE)" "$(CORE)/tetris_core.c" panels.c -o current-probe
	./current-probe "$(FRAMES)/a1-final.ppm" "$(FRAMES)/c67-drag.ppm"

comparison: inputs
	cd "$(CORE)" && sha256sum -c "$(CURDIR)/comparison.sha256"
	/usr/bin/cc $(FLAGS) -I "$(CORE)" "$(CORE)/tetris_core.c" panels.c -o comparison-probe
	./comparison-probe "$(FRAMES)/a1-final.ppm" "$(FRAMES)/c67-drag.ppm"

.PHONY: host test integration long target soak link-soak
host:
	python3 base/tools/build.py app --host
test: host
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tests/drum-pcm.c -lm -o app/build/host/drum-pcm
	app/build/host/drum-pcm
	python3 -B tests/dsp-profile.py
	python3 -B tests/composer-load.py --seconds 65
	python3 tests/test_identity.py
	python3 tests/test_mvp.py
	python3 -B tests/screen.py
	python3 -B tests/flasher.py
	python3 -B tests/display.py
	python3 -B tests/screen_load.py
	python3 -B tests/performance.py
	python3 -B tests/navigation.py
	app/build/host/sol-1_host tests/bta.txt app/build/host
	app/build/host/sol-1_host tests/launcher-views.txt app/build/host
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tests/run.c -o app/build/host/run-test
	app/build/host/run-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tests/codec-load.c -o app/build/host/codec-load
	app/build/host/codec-load
	app/build/host/sol-1_host tests/panel.txt app/build/host
	app/build/host/sol-1_host tests/store.txt app/build/host
	app/build/host/sol-1_host tests/space.txt app/build/host
	app/build/host/sol-1_host tests/modes.txt app/build/host
	app/build/host/sol-1_host tests/tuning.txt app/build/host
	app/build/host/sol-1_host tests/cosmic-keys.txt app/build/host
	app/build/host/sol-1_host tests/composer.txt app/build/host
	app/build/host/sol-1_host tests/score.txt app/build/host
	app/build/host/sol-1_host tests/run.txt app/build/host
	app/build/host/sol-1_host tests/cabin.txt app/build/host
	app/build/host/sol-1_host tests/cabin-mix.txt app/build/host
	app/build/host/sol-1_host tests/cabin-layers.txt app/build/host
	app/build/host/sol-1_host tests/cabin-recovery.txt app/build/host
	app/build/host/sol-1_host tests/timeline.txt app/build/host
	app/build/host/sol-1_host tests/timeline-storm.txt app/build/host
	app/build/host/sol-1_host tests/timeline-audio.txt app/build/host
	app/build/host/sol-1_host tests/mood.txt app/build/host
	app/build/host/sol-1_host tests/project.txt app/build/host
	python3 -B tests/project-full.py
integration: test
	node tests/display-ui.mjs
	python3 -B tests/test_cabin_load.py
	python3 -B tests/test_series_flash.py
	python3 -B tests/test_release_02.py
	$(CC) -std=c11 -O2 tests/phase.c -o app/build/host/phase
	app/build/host/phase > app/build/host/phase.txt
	node tests/integration.mjs
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Icore/include core/tests/cabin.c -o app/build/host/cabin-contract
	node tests/cabin-contract.mjs
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Icore/include core/tests/timeline.c -o app/build/host/timeline-contract
	node tests/timeline-contract.mjs
	node tests/project-contract.mjs
	node tests/project-link.mjs
	node tests/output-status.mjs

long: host
	app/build/host/sol-1_host tests/session-long.txt app/build/host

soak: host
	python3 -B tests/series_soak.py
	app/build/host/sol-1_host tests/soak.txt app/build/host

link-soak: host
	python3 -B tests/screen_load.py --long
	node tests/link-soak.mjs
	node tests/cabin-soak.mjs
	node tests/cabin-soak.mjs --mixed
	node tests/cabin-soak.mjs --mixed --storm

target:
	python3 base/tools/build.py app
	python3 tests/panel_target.py app/build/unity.opt.ll
	cd app/build && sha256sum sol-1.fwsc >sol-1.fwsc.sha256
	python3 tools/check_package.py

RELEASE := 0.6.0
.PHONY: release
release:
	python3 base/tools/build.py app --release $(RELEASE)
	python3 tests/panel_target.py app/build/unity.opt.ll
	cd app/build && sha256sum sol-1-$(RELEASE).fwsc >sol-1-$(RELEASE).fwsc.sha256
	python3 tools/check_package.py --release $(RELEASE)
	@for file in LICENSE core/NOTICE base/NOTICE base/LICENSING.md base/LICENSES/*.txt base/assets/fonts/Barlow-OFL.txt base/bsp/NOTICE base/bsp/LICENSING.md base/bsp/LICENSES/*.txt; do \
		printf '\n===== %s =====\n\n' "$$file"; cat "$$file" || exit 1; \
	done >app/build/sol-1-$(RELEASE)-notices.txt

.PHONY: bench
bench:
	sh bench/build.sh

.PHONY: mvp
mvp: target bench
	python3 tools/verify_clean.py --mvp

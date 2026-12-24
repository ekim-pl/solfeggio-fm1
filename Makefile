.PHONY: host test integration
host:
	python3 base/tools/build.py app --host
test: host
	app/build/host/sol-1_host tests/panel.txt app/build/host
	app/build/host/sol-1_host tests/store.txt app/build/host
	app/build/host/sol-1_host tests/space.txt app/build/host
integration: test
	$(CC) -std=c11 -O2 tests/phase.c -o app/build/host/phase
	app/build/host/phase > app/build/host/phase.txt
	node tests/integration.mjs

.PHONY: host test integration
host:
	python3 base/tools/build.py app --host
test: host
	app/build/host/sol-1_host tests/panel.txt app/build/host
integration: test
	node tests/integration.mjs

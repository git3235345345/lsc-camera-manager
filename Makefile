.PHONY: check test build clean
check:
	sh scripts/check.sh

test:
	sh scripts/test-host.sh

build:
	sh scripts/build.sh

clean:
	rm -rf build

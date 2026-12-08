SHELL := /bin/bash
PYTHON ?= python3

.PHONY: all win32 assets test clean docker-builder iso-amd64 iso-i386 iso-all

all: win32 assets test

win32:
	$(MAKE) -C src/win32 all

assets:
	$(PYTHON) src/branding/generate_assets.py --out src/branding/generated

test:
	$(PYTHON) -m unittest discover -s src/bridge -p "test_*.py" -v
	$(PYTHON) src/branding/generate_assets.py --out /tmp/satos-assets-check --verify

docker-builder:
	docker build -t satos-builder:latest -f docker/Dockerfile.builder .

iso-amd64: docker-builder
	mkdir -p out
	docker run --rm --privileged -v "$(CURDIR):/src:ro" -v "$(CURDIR)/out:/work" \
		satos-builder:latest /src/build/build-iso.sh --arch amd64 --work /work

iso-i386: docker-builder
	mkdir -p out
	docker run --rm --privileged -v "$(CURDIR):/src:ro" -v "$(CURDIR)/out:/work" \
		satos-builder:latest /src/build/build-iso.sh --arch i386 --work /work

iso-all: iso-amd64 iso-i386

clean:
	$(MAKE) -C src/win32 clean
	rm -rf src/branding/generated

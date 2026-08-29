.PHONY: all epub clean check

all: epub

epub:
	./scripts/build.sh

check: epub
	bash ./scripts/check-epub.sh dist/esp32-for-software-engineers.epub

clean:
	rm -f dist/esp32-for-software-engineers.epub

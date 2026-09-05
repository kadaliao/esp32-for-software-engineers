.PHONY: all epub html clean check check-strict test-check check-examples

all: epub html

epub:
	./scripts/build.sh

html:
	./scripts/build.sh html

check: epub
	bash ./scripts/check-epub.sh dist/esp32-for-software-engineers.epub

check-strict: epub
	bash ./scripts/check-epub.sh dist/esp32-for-software-engineers.epub --strict

test-check:
	PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s scripts -p 'test_*.py' -v

check-examples:
	bash examples/build-all.sh

clean:
	rm -f dist/esp32-for-software-engineers.epub dist/esp32-for-software-engineers.html

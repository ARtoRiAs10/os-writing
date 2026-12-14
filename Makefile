.PHONY: build test lint clean boot-final

CHAPTERS := ch02-boot-process ch03-boot-sector ch04-protected-mode ch05-kernel ch06-drivers ch07-processes final-os

build: ## Build every chapter (-Werror clean)
	@for d in $(CHAPTERS); do echo "== $$d =="; $(MAKE) -C os-from-scratch/$$d || exit 1; done

test: ## Host unit tests + QEMU boot smoke tests
	python3 -m pytest tests/ -q

lint:
	ruff check tests benchmarks && ruff format --check tests benchmarks

boot-final: ## Boot the final OS in QEMU (graphical)
	$(MAKE) -C os-from-scratch/final-os run

clean:
	@for d in $(CHAPTERS); do $(MAKE) -C os-from-scratch/$$d clean >/dev/null 2>&1 || true; done

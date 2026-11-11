SUBDIRS = my_malloc minish kv_store

all:
	@for dir in $(SUBDIRS); do \
		echo "=== Building $$dir ==="; \
		$(MAKE) -C $$dir all; \
	done

debug:
	@for dir in $(SUBDIRS); do \
		echo "=== Building $$dir (debug) ==="; \
		$(MAKE) -C $$dir debug; \
	done

sanitize:
	@for dir in $(SUBDIRS); do \
		echo "=== Building $$dir (sanitize) ==="; \
		$(MAKE) -C $$dir sanitize; \
	done

release:
	@for dir in $(SUBDIRS); do \
		echo "=== Building $$dir (release) ==="; \
		$(MAKE) -C $$dir release; \
	done

test: all
	bash test_all.sh

clean:
	@for dir in $(SUBDIRS); do \
		echo "=== Cleaning $$dir ==="; \
		$(MAKE) -C $$dir clean; \
	done

.PHONY: all debug sanitize release test clean $(SUBDIRS)


SUBDIRS = lib330  lib660/lib660  q330agent  q660agent

.PHONY: all clean


$all:
	for dir in $(SUBDIRS); do \
                cd $$dir  && make && cd -;\
        done

clean:
	for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done

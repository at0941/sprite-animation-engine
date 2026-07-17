CC = gcc
CFLAGS = -Wall -Wextra -Werror -Wvla -std=c11 -fPIC

SRCS = image.c scene.c layer.c render.c
OBJS = $(SRCS:.c=.o)

default: sae.o demo tests/test_sae

demo: demo.c sae.o | sae.h
	gcc $^ -o $@

tests/test_sae: tests/test_sae.c $(OBJS) | sae.h sae_internal.h
	$(CC) -Wall -Wextra -Werror -Wvla -std=c11 $^ -o $@

test: tests/test_sae
	./tests/test_sae

sae.o: sae_internal.h | sae.h
	$(CC) $(CFLAGS) -c image.c    -o image_tmp.o
	$(CC) $(CFLAGS) -c scene.c    -o scene_tmp.o
	$(CC) $(CFLAGS) -c layer.c -o layer_tmp.o
	$(CC) $(CFLAGS) -c render.c    -o render_tmp.o
	ld -r image_tmp.o scene_tmp.o layer_tmp.o render_tmp.o -o sae.o
	rm -f image_tmp.o scene_tmp.o layer_tmp.o render_tmp.o

%.o: %.c sae_internal.h | sae.h
	$(CC) $(CFLAGS) -c $< -o $@

API_DOC=SpriteAnimationEngineRefman.pdf
doc: $(API_DOC)

# Generates a doxygen configuration file
Doxyfile:
	doxygen -g
	# Adjust params
	sed -i 's/\(GENERATE_HTML *= *\).*/\1NO/g' $@
	sed -i 's/\(EXTRACT_ALL *= *\).*/\1YES/g' $@
	sed -i 's/\(INPUT *= *\).*/\1"sae.h"/g' $@
	sed -i 's/\(PROJECT_NAME *= *\).*/\1"Sprite Animation Engine"/g' $@
	sed -i 's/\(OPTIMIZE_OUTPUT_FOR_C *= *\).*/\1YES/g' $@

$(API_DOC): DOC_MAKEFILE=latex/Makefile
$(API_DOC): DOC_TOP=latex/refman.tex
$(API_DOC): Doxyfile | sae.h
	doxygen $^
	# Don't index
	sed -i 's/\t$$(MKIDX/\t#/g'             $(DOC_MAKEFILE)
	# Remove some dead chapters and ToC
	sed -i 's/^ *\\clearemptydoublepage//g' $(DOC_TOP)
	sed -i 's/^ *\\tableofcontents//g'      $(DOC_TOP)
	sed -i 's/^ *\\chapter{File Index}//g'  $(DOC_TOP)
	sed -i 's/^ *\\input{files}//g'         $(DOC_TOP)
	cd latex && make
	cp latex/refman.pdf $@

clean:
	rm -f sae.o
	rm -f $(OBJS)
	rm -f tests/test_sae
	rm -f demo
	rm -f demo_frame.argb
	rm -f Doxyfile
	rm -rf latex

clobber: clean
	rm -f $(API_DOC)

.PHONY: doc clean clobber default test

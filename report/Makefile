all: design.pdf dd2-uml.pdf

.PHONY: all clean

uml/uml.pdf: uml/*.uml
	$(MAKE) -C uml

dd2-uml.pdf: uml/uml.pdf
	cp $^ $@

design.pdf: design.md
	pandoc -i design.md -o design.pdf

clean:
	rm -f design.pdf dd2-uml.pdf
	$(MAKE) -C uml clean

all: plan.pdf uml/uml.pdf

.PHONY: all clean

uml/uml.pdf: uml/*.uml
	$(MAKE) -C uml

plan.pdf: plan.md
	pandoc -i plan.md -o plan.pdf

clean:
	rm plan.pdf
	$(MAKE) -C uml clean

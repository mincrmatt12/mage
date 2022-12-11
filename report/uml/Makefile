uml.pdf: uml.png
	img2pdf $^ --output $@

%.png: %.uml
	plantuml $^

uml-row0.png: entity.png event.png math.png
	convert $^ +append $@

uml-row1.png: drawui.png collidephys.png
	convert $^ +append $@

uml.png: uml-row0.png uml-row1.png
	convert $^ -append $@

.PHONY: clean

clean: 
	rm *.png *.pdf

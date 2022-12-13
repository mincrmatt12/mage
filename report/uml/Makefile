uml.pdf: uml.png
	img2pdf $^ --output $@

%.png: %.uml
	plantuml -DPLANTUML_LIMIT_SIZE=8192 $^

uml-row0.png: entity.png drawui.png math.png
	convert $^ +append $@

uml-row1.png: event.png collidephys.png prefab.png
	convert $^ +append $@

uml.png: uml-row0.png uml-row1.png data.png
	convert $^ -append $@

.PHONY: clean

clean: 
	rm *.png *.pdf

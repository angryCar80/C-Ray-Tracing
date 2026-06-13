default:
	gcc -O3 -march=native -ffast-math -fopenmp main.c -o build/main -lSDL3 -lSDL3_ttf -lm
run:
	./build/main

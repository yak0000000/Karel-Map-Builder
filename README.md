#Map builder for Karel

This is a local beta version of https://karelmapbuilder.surge.sh/ 
Now you can create maps without the internet and in a matter of seconds.

How to run it
1) Check that all files are present:

program.c
Makefile
input.txt

2) Insert your map starting with CORNER,  ending with the last coordinate of the x-axis
Example:

```bash 
CORNER  FACING  BEEP-BAG  BEEP-CORNER
 (1, 1)   EAST      99         0
ST.+-----------------------------------------------+
 7 | . | .   . | . | .   .   .   .   . | .   . | . |
   |---+   +---+   +---+           +---+       +---|
 6 | .   . | .   .   . | .   .   . | .   .   .   . |
   |       |           |           |   |           |
 5 | .   . | .   .   . | .   .   . | . | .   .   . |
   |       +---+       |           |   |           |
 4 | .   .   . | .   . | .   .   . | . | .   .   . |
   |           |       |           |   |           |
 3 | .   .   . | .   . | .   .   . | . | .   .   . |
   |   |   |   |   |   |   |   |   |   |   |   |   |
 2 | . | . | . | . | . | . | . | . | . | . | . | . |
   |---+   +---+---+   +---+   +---+   +---+   +---|
 1 | >   .   .   .   .   .   .   .   .   .   .   . |
   +-----------------------------------------------+
     1   2   3   4   5   6   7   8   9   10  11  12 AVE.
```
3)  Run the command :
```bash
make program && ./program input.txt map.kw
```
or 
```bash
gcc -std=c11 program.c -lm -o program && ./program input.txt map.kw
```
Now you have your map in map.kw.

!!! Please note that this is only a beta version, so errors are possible.

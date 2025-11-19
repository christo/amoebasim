Make a Monte Carlo simulation of a 2D grid with configured width and height and
a configured palette of fixed size that updates the contents on each iteration.
The initial state, palette and dimensions can be taken from a command line image
file or start as random colours in each location. Input images must be
colour-quantized to match the configured palette size. The palette size can also
be received as a command line parameter.

Each iteration, a randomly chosen cell is compared with each of its 8 neighbours
to decide if the two should swap places. Note cells at the edge or corner of the
image are considered to have fewer neighbours. To decide whether such a swap
occurs and with which neighbour, consider each such swap and score it based on
the following method. First calculate the resulting sizes of each contiguous
region of pixels of the same colour for each of the two pixels. Contiguous
regions only connect horizontally and vertically (as per a typical flood fill).
If swapping the pixel with a neighbour results in one region of 5 pixels and
another region of 2 pixels, the combined region score for that swap is the sum:
5 + 2 = 7. Once the region score is calculated, for both of the two pixels, the
number of immediate neighbours of the same colour horizontally, vertically and
diagonally, considering all 8 such neighbours, this number is added to the total
such that immediate neighbours may effectively be counted twice. Note this is
done for each of the two pixels being swapped.

The randomly chosen pixel should be swapped with the neighbour that results in
the highest total score. If two or more of the 9 possibilities (8 possible pixel
swap choices and the 9th choice being no swap), have scores that are the same,
then randomly choose from amongst the tied top scores. This may or may not
result in a swap.

Implement this in C with SDL2 and a Makefile and emphasise runtime performance.
By default, update the view on every frame but accept a command line parameter
of a positive integer to specify how many frames are calculated per displayed
frame (the default is 1).

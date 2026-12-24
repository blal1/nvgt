# random_gamerand
A generator that uses the GameRand algorithm, by Ian C. Bullard.

1. `random_gamerand();`
2. `random_gamerand(uint seed);`

## Arguments:
* uint seed (2): the starting point of the generator. Without it, random bytes from the operating system are used.

## Remarks:
It is based on an "Image of the Day" posted by Stephan Schaem. More information here:
http://www.flipcode.com/archives/07-15-2002.shtml

It is very fast, but the quality of its numbers and the length of its sequence are lower than those of the other generators.

See the random_interface documentation above to learn how to use this class.

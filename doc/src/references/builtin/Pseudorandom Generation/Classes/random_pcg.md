# random_pcg
A generator that uses the PCG (Permuted Congruential Generator) algorithm. This is the class that NVGT uses for its default generator.

1. `random_pcg();`
2. `random_pcg(uint seed);`

## Arguments:
* uint seed (2): the starting point of the generator. Without it, random bytes from the operating system are used.

## Remarks:
PCG is a family of simple fast space-efficient statistically good algorithms for random number generation.

More information can be found here:
http://www.pcg-random.org/

See the random_interface documentation above to learn how to use this class.

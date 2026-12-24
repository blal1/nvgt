# random_well
A generator that uses the WELL (Well Equidistributed Long-period Linear) algorithm by F. Panneton, P. L'Ecuyer and M. Matsumoto.

1. `random_well();`
2. `random_well(uint seed);`

## Arguments:
* uint seed (2): the starting point of the generator. Without it, random bytes from the operating system are used.

## Remarks:
More information in the original paper:
http://www.iro.umontreal.ca/~panneton/WELLRNG.html

This code is originally based on WELL512 C/C++ code written by Chris Lomont (published in Game Programming Gems 7) and placed in the public domain.
http://lomont.org/Math/Papers/2008/Lomont_PRNG_2008.pdf

See the random_interface documentation above to learn how to use this class.

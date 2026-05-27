#!/bin/sh -x

# Generate a long running job by asking the server to factorize 2^64-53,
# the largest 64 bit prime. Takes about one minute on my machine.

exec ./client 18446744073709551557

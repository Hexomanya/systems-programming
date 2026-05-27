#!/bin/sh -x

# Generate a job with medium run time by asking the server to factorize 2^61-1.
# Takes about 18 seconds on my machine.

exec ./client 2305843009213693951

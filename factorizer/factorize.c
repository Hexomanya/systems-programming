#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include "factorize.h"

uint64_t *factorize(uint64_t number, uint8_t *factorCount)
{
	if(number == 0U)
	{
		errno = EDOM;
		return NULL;
	}

	/* The maximum value of a uint64_t is 2^64-1.
	 * 2^64 consists of 64 prime factors, all being 2.
	 * As 2 is the lowest prime number, 64 is the maximum count of
	 * prime factors in numbers up to 2^64.
	 * We even only have 2^64-1 as the maximum number, so 64 is
	 * sufficient anyway. */
	uint64_t *res = calloc(64, sizeof(*res));
	if(res == NULL)
		return NULL;

	size_t n = 0U;
	uint64_t i = 2U;

	for(;;)
	{
		bool foundFactor = false;

#ifdef SLOW
		for(; i < number; ++i)
#else
		for(; i <= (uint64_t)sqrt(number); ++i)
#endif
		{
			if(number % i == 0U)
			{
				foundFactor = true;
				res[n] = i;
				++n;
				number /= i;
				break;
			}
		}

		if(!foundFactor)
		{
			res[n] = number;
			if(factorCount != NULL)
			{
				assert(n+1U <= 0xffU);
				*factorCount = (uint8_t)(n+1U);
			}
			return res;
		}
	}
}

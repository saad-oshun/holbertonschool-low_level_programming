#include "main.h"

/**
 * check_divisor - checks whether n has a divisor from d upwards
 * @n: the number
 * @d: the current divisor to test
 *
 * Return: 1 if n has no divisor in [d, sqrt(n)], 0 otherwise
 */
int check_divisor(int n, int d)
{
	if ((long)d * d > n)
		return (1);
	if (n % d == 0)
		return (0);
	return (check_divisor(n, d + 1));
}

/**
 * is_prime_number - checks if an integer is a prime number
 * @n: the number
 *
 * Return: 1 if n is prime, 0 otherwise
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);
	return (check_divisor(n, 2));
}

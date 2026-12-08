#include "main.h"

/**
 * find_sqrt - searches for the natural square root of n
 * @n: the number
 * @guess: the current candidate
 *
 * Return: the natural square root of n, or -1 if there is none
 */
int find_sqrt(int n, int guess)
{
	if ((long)guess * guess > n)
		return (-1);
	if (guess * guess == n)
		return (guess);
	return (find_sqrt(n, guess + 1));
}

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: the number
 *
 * Return: the natural square root of n, or -1 if there is none
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);
	return (find_sqrt(n, 0));
}

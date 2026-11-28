#include "function_pointers.h"

/**
 * print_name - prints a name using the given function
 * @name: name to print
 * @f: pointer to the printing function
 *
 * Return: Nothing.
 */
void print_name(char *name, void (*f)(char *))
{
	if (name == NULL || f == NULL)
		return;
	f(name);
}

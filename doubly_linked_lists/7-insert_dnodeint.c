#include <stdlib.h>
#include "lists.h"

/**
 * insert_dnodeint_at_index - inserts a new node at a given position
 * @h: address of the pointer to the head of the list
 * @idx: index where the new node should be added, starting at 0
 * @n: value of the new node
 *
 * Return: the address of the new node, or NULL if it failed
 */
dlistint_t *insert_dnodeint_at_index(dlistint_t **h, unsigned int idx, int n)
{
	dlistint_t *prev, *new;

	if (h == NULL)
		return (NULL);
	if (idx == 0)
		return (add_dnodeint(h, n));
	prev = *h;
	while (prev != NULL && idx > 1)
	{
		prev = prev->next;
		idx--;
	}
	if (prev == NULL)
		return (NULL);
	if (prev->next == NULL)
		return (add_dnodeint_end(h, n));
	new = malloc(sizeof(dlistint_t));
	if (new == NULL)
		return (NULL);
	new->n = n;
	new->prev = prev;
	new->next = prev->next;
	prev->next->prev = new;
	prev->next = new;
	return (new);
}

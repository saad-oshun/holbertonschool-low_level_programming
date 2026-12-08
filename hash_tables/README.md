# C - Hash tables

A hash table in C that uses the djb2 hash function and chaining (a linked list in each slot) to handle collisions.

| File | Description |
|------|-------------|
| `hash_tables.h` | Header: `hash_node_t` and `hash_table_t` structs and prototypes |
| `0-hash_table_create.c` | Creates a hash table |
| `1-djb2.c` | The djb2 hash function |
| `2-key_index.c` | Returns the index of a key in the array |
| `3-hash_table_set.c` | Adds or updates a key/value pair (new nodes go at the beginning of the list) |
| `4-hash_table_get.c` | Returns the value associated with a key |
| `5-hash_table_print.c` | Prints the table as `{'key': 'value', ...}` |
| `6-hash_table_delete.c` | Frees the whole table |

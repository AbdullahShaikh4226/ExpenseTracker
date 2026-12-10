`ExpenseList.h` is empty right now. Following the plan, it needs these, in this order:

1. **Include guard.**
2. **Include `Date.h`**, because each expense stores a `Date`.
3. **`Expense` struct** (one node):
   - id (`int`)
   - amount (`double`)
   - category (`char` array, 24)
   - note (`char` array, 64)
   - date (`Date`)
   - `prev` and `next` pointers
4. **`ExpenseList` struct:** `head`, `tail` and `count`.
5. **Function prototypes:**

| Function | Purpose |
|---|---|
| `listInsert` | Adds a node in date order. Checks the tail first, which is the fast case. |
| `listUnlink` | Removes a node by id and returns it without freeing it, so undo can put it back. |
| `findById` | Finds a node by id, for delete and edit. |
| `printForward` / `printBackward` | Prints oldest first from `head`, or newest first from `tail`. |
| `filterCategory` | Prints one category's expenses, ignoring upper/lower case. |
| `filterRange` | Prints expenses between two dates. Stops early because the list is sorted. |
| `filterAmount` | Prints expenses between a minimum and maximum amount. |
| `searchNote` | Prints expenses whose note contains a word. |
| `listFree` | Frees every node at exit. |

Each function takes a pointer to the `ExpenseList`. The ones that only read the list (the prints, filters, search and `findById`) can take it as `const`.
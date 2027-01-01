# Object Model

Definitions and implementations of the object model are in: [object.h](/kernel/include/kernel/object.h) and [object.c](/kernel/core/object.c)

## Ownership model

The object hierarchy owns registered objects through
reference counting.

### Parent-child relationship

- A parent owns a strong reference to each registered child.
- A child holds a borrowed reference to its parent.
- A parent cannot be unregistered while it has registered children (each object has a list of children).
- Unregistering a child removes the parent's ownership reference.
- A child may outlive its parent if other strong references still exist, but it must no longer access the parent after being unregistered.

## Object Lifecycle

An object can be in one of the following states:
- `OBJECT_STATE_INITIALIZED`
- `OBJECT_STATE_REGISTERED`
- `OBJECT_STATE_DYING`

### State Transitions

1. When an object is initialized with `object_init()` its reference count is 1. The caller owns the initial reference.
2. When `object_register()` is invoked:
    - The parent acquires a strong reference to the object is being registered.
    - The parent adds the new object into its children list.
    - The new object sets the pointer to its parent (borrowed reference).
    - Its state transitions to `OBJECT_STATE_REGISTERED`.
3. When `object_unregister()` is invoked:
    - The object must have no registered children.
    - It is removed from the parent's children.
    - Its parent pointer is cleared.
    - Its state transitions to `OBJECT_STATE_DYING`.
    - The parent's strong reference to it is released.
4. When the reference count reaches zero, the object's release callback is invoked. The object can no longer be accessed, and its lifetime ends.

### State Diagram

```mermaid
stateDiagram
    [*] --> INITIALIZED: object_init()

    INITIALIZED --> REGISTERED: object_register()

    REGISTERED --> DYING: object_unregister()

    DYING --> [*]: refcount == 0 / release()
```

### State Invariants

#### INITIALIZED

- The object has been initialized but is not part of an object hierarchy.
- Its parent pointer is `NULL`.
- Its children list is empty.
- Its initial reference is owned by the caller.
- It can be registered.

#### REGISTERED

- The object belongs to exactly one parent.
- Its parent holds a strong reference to it.
- Its parent pointer is borrowed.
- It can be unregistered, only if has no registered children.

#### DYING

- The object is no longer part of the object hierarchy.
- Its parent pointer is `NULL`.
- It cannot be registered again.
- It cannot acquire new references.
- Existing strong references may still keep it alive.
- Its release callback runs when its reference count reaches zero.

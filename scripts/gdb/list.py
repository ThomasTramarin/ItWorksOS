import gdb
import shlex

from common import container_of, get_field, format_address


def list_walk(head_expr, container_type_name, member_name, limit=256):
    """Walk a circular intrusive list and yield container pointers."""

    container_type = gdb.lookup_type(
        container_type_name
    ).strip_typedefs()

    member = get_field(container_type, member_name)
    node_type = member.type.strip_typedefs()

    if node_type.code == gdb.TYPE_CODE_PTR:
        raise gdb.GdbError(
            f"{member_name} must be an embedded list node"
        )

    node_ptr_type = node_type.pointer()

    head = gdb.parse_and_eval(head_expr).cast(node_ptr_type)
    head_address = int(head)

    if head_address == 0:
        raise gdb.GdbError("Sentinel is NULL")

    current = head.dereference()["next"].cast(node_ptr_type)

    visited = set()
    count = 0

    while int(current) != head_address:
        node_address = int(current)

        if node_address == 0:
            raise gdb.GdbError("List contains a NULL next pointer")

        if node_address in visited:
            raise gdb.GdbError(
                f"Unexpected cycle at {format_address(current)}"
            )

        if count >= limit:
            raise gdb.GdbError(
                f"Traversal limit reached ({limit})"
            )

        visited.add(node_address)

        container = container_of(
            current,
            container_type,
            member_name
        )

        yield container

        current = current.dereference()["next"].cast(node_ptr_type)
        count += 1


class ListWalkCommand(gdb.Command):
    """list-walk SENTINEL "TYPE" MEMBER [LIMIT]"""

    def __init__(self):
        super().__init__("list-walk", gdb.COMMAND_DATA)

    def invoke(self, arg, from_tty):
        argv = shlex.split(arg)

        if len(argv) not in (3, 4):
            raise gdb.GdbError(
                'Usage: list-walk SENTINEL "TYPE" MEMBER [LIMIT]'
            )

        head_expr, type_name, member_name = argv[:3]

        try:
            limit = int(argv[3]) if len(argv) == 4 else 256
        except ValueError:
            raise gdb.GdbError("LIMIT must be an integer")

        if limit <= 0:
            raise gdb.GdbError("LIMIT must be greater than zero")

        for index, item in enumerate(
            list_walk(head_expr, type_name, member_name, limit)
        ):
            print(f"[{index}] @ {format_address(item)}")
            print(item.dereference())


ListWalkCommand()
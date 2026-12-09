
import gdb


def get_field(type_, name):
    """Return a field from a GDB type."""

    type_ = type_.strip_typedefs()

    for field in type_.fields():
        if field.name == name:
            return field

    raise gdb.GdbError(
        f"Field '{name}' not found in {type_}"
    )


def container_of(ptr, container_type, member_name):
    """
    Return a pointer to the structure containing an embedded member.

    Equivalent to the C container_of() macro.
    """

    container_type = container_type.strip_typedefs()
    member = get_field(container_type, member_name)

    if member.bitpos is None or member.bitpos % 8 != 0:
        raise gdb.GdbError(
            f"Member '{member_name}' has no byte-aligned offset"
        )

    offset = member.bitpos // 8
    address = int(ptr) - offset

    return gdb.Value(address).cast(
        container_type.pointer()
    )


def read_string(ptr):
    """Read a C string from a GDB pointer."""

    if int(ptr) == 0:
        return "<NULL>"

    try:
        return ptr.string()
    except (gdb.MemoryError, gdb.error):
        return "<invalid string>"


def format_address(ptr):
    """Format a pointer as a 32-bit hexadecimal address."""

    return f"0x{int(ptr):08x}"

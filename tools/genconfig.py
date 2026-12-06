
#!/usr/bin/env python3

from pathlib import Path
import re
import sys


class RawValue(str):
    """A value emitted without additional formatting."""


def parse_value(value):
    if value == "y":
        return True

    if value == "n":
        return False

    if value.startswith('"') and value.endswith('"'):
        return value[1:-1]

    if value.startswith('"') or value.endswith('"'):
        raise ValueError("unterminated string")

    try:
        return int(value, 0)
    except ValueError:
        pass

    return RawValue(value)


def parse_config(config_path):
    config = {}

    with open(config_path, "r", encoding="utf-8") as f:
        for line_num, line in enumerate(f, start=1):
            line = line.strip()

            if not line or line.startswith("#"):
                continue

            if "=" not in line:
                raise ValueError(f"line {line_num}: missing '='")

            key, value = line.split("=", 1)

            key = key.strip()
            value = value.strip()

            if not re.fullmatch(r"CONFIG_[A-Za-z0-9_]+", key):
                raise ValueError(
                    f"line {line_num}: invalid configuration key '{key}'"
                )

            if not value:
                raise ValueError(
                    f"line {line_num}: empty configuration value"
                )

            if key in config:
                raise ValueError(
                    f"line {line_num}: duplicate option '{key}'"
                )

            try:
                config[key] = parse_value(value)
            except ValueError as e:
                raise ValueError(f"line {line_num}: {e}") from e

    return config


def format_c_value(value):
    if isinstance(value, bool):
        return "1"

    if isinstance(value, int):
        return str(value)

    if isinstance(value, RawValue):
        return str(value)

    if isinstance(value, str):
        escaped = value.replace("\\", "\\\\").replace('"', '\\"')
        return f'"{escaped}"'

    raise TypeError(f"unsupported configuration value: {value!r}")


def format_make_value(value):
    if isinstance(value, bool):
        return "y" if value else "n"

    if isinstance(value, int):
        return str(value)

    if isinstance(value, RawValue):
        return str(value)

    if isinstance(value, str):
        return value

    raise TypeError(f"unsupported configuration value: {value!r}")


def generate_header(config):
    lines = [
        "#ifndef IWOS_CONFIG_H",
        "#define IWOS_CONFIG_H",
        "",
    ]

    for key, value in config.items():
        # Disabled boolean options remain undefined.
        if isinstance(value, bool) and not value:
            continue

        lines.append(f"#define {key} {format_c_value(value)}")

    lines.extend(["", "#endif", ""])

    return "\n".join(lines)


def generate_makefile(config):
    lines = []

    for key, value in config.items():
        lines.append(f"{key} := {format_make_value(value)}")

    return "\n".join(lines) + "\n"


def write_if_changed(path, content):
    path.parent.mkdir(parents=True, exist_ok=True)

    if path.exists():
        current = path.read_text(encoding="utf-8")

        if current == content:
            return False

    path.write_text(content, encoding="utf-8")
    return True


def main():
    if len(sys.argv) != 3:
        print(
            "Usage: genconfig.py <config-file> <output-directory>",
            file=sys.stderr,
        )
        return 2

    config_file = Path(sys.argv[1])
    output_dir = Path(sys.argv[2])

    try:
        config = parse_config(config_file)

        header_changed = write_if_changed(
            output_dir / "config.h",
            generate_header(config),
        )

        makefile_changed = write_if_changed(
            output_dir / "config.mk",
            generate_makefile(config),
        )

    except (ValueError, OSError, TypeError) as e:
        print(f"genconfig: error: {e}", file=sys.stderr)
        return 1

    if header_changed or makefile_changed:
        print(f"Configuration generated in {output_dir}")
    else:
        print("Configuration is up to date")

    return 0


if __name__ == "__main__":
    sys.exit(main())

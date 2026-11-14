"""Compile the checked-in Possessions theme into native resources."""

import json
import re
from pathlib import Path

import methods


def compile_theme(text):
    declarations = []
    statements = []
    resources = {}
    current = None
    is_theme = False

    def expression(value):
        reference = re.fullmatch(r'(ExtResource|SubResource)\("([^"\n]+)"\)', value)
        if reference:
            return resources[reference[2]]
        if re.fullmatch(r'"(?:[^"\\]|\\.)*"', value):
            return json.dumps(json.loads(value))
        if value in ("true", "false"):
            return value
        if re.fullmatch(r"-?\d+(?:\.\d+)?", value):
            return value
        if re.fullmatch(r"Color\(-?[\d.]+(?:, -?[\d.]+){3}\)", value):
            return value
        raise ValueError(f"Unsupported theme value: {value}")

    for raw in text.splitlines():
        line = raw.strip()
        if not line or line.startswith(";"):
            continue
        if line.startswith("[gd_resource "):
            continue
        if line.startswith("[ext_resource "):
            fields = dict(re.findall(r'(\w+)="([^"]+)"', line))
            if fields["type"] == "Texture2D":
                name = f"texture_{len(resources)}"
                asset = (
                    Path(fields["path"].removeprefix("res://")).relative_to("Resources/Textures/Controls").as_posix()
                )
                declarations += [
                    f"Ref<SharedTexture> {name};",
                    f"{name}.instantiate();",
                    f"{name}->set_asset({json.dumps(asset)});",
                ]
                resources[fields["id"]] = name
            else:
                raise ValueError(f"Unsupported theme external resource: {fields['type']}")
        elif line.startswith("[sub_resource "):
            fields = dict(re.findall(r'(\w+)="([^"]+)"', line))
            if fields["type"] not in ("StyleBoxTexture", "StyleBoxEmpty"):
                raise ValueError(f"Unsupported theme subresource: {fields['type']}")
            name = f"style_{len(resources)}"
            resources[fields["id"]] = name
            declarations += [f"Ref<{fields['type']}> {name};", f"{name}.instantiate();"]
            current = name
        elif line == "[resource]":
            current = "p_theme"
            is_theme = True
        else:
            key, value = line.split(" = ", 1)
            if current is None:
                raise ValueError("Theme property outside a resource")
            statement = f"{current}->set({json.dumps(key)}, {expression(value)});"
            (statements if is_theme else declarations).append(statement)
    return "\n".join("\t" + line for line in declarations + statements)


def make_header(target, source, env):
    theme = Path(str(source[0]))
    body = compile_theme(theme.read_text(encoding="utf-8"))
    with methods.generated_wrapper(str(target[0])) as file:
        file.write(
            '#include "possessions_theme.h"\n#include "shared_texture.h"\n#include "scene/resources/style_box_texture.h"\n\n'
        )
        file.write("void apply_possessions_theme(const Ref<Theme> &p_theme) {\n")
        file.write(body)
        file.write("\n}\n")

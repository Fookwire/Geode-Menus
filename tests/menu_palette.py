"""Run from the repository root with Python, moderngl and a headless EGL driver."""

import re
import struct
from pathlib import Path

import moderngl as gl

ctx = gl.create_standalone_context(backend="egl")
source = Path("src/modify/MenuPalette.hpp").read_text()
vertex, fragment = re.findall(r'R"glsl\((.*?)\)glsl"', source, re.S)

# Lime base, highlight, shadow, cyan trim and neutral/foreground pixels.
colors = [
    (115, 216, 10), (173, 255, 61), (78, 156, 3), (15, 242, 236),
    (255, 255, 255), (0, 0, 0), (130, 130, 130), (255, 204, 5),
]
pixels = b"".join(bytes((*rgb, 255)) for rgb in colors) + bytes(4)
size = (len(pixels) // 4, 1)
texture = ctx.texture(size, 4, pixels)
texture.use()
target = ctx.simple_framebuffer(size, components=4)
target.use()
quad = ctx.buffer(b"".join(
    struct.pack("8f", x, y, (x+1)/2, (y+1)/2, 1, 1, 1, 1)
    for x, y in [(-1, -1), (1, -1), (-1, 1), (1, 1)]
))

for skin in ("BUTTON", "FRAME", "TITLE"):
    program = ctx.program(
        vertex_shader="#version 120\nuniform mat4 CC_MVPMatrix;\n" + vertex,
        fragment_shader=f"#version 120\n#define {skin}\n" + fragment,
    )
    program["CC_MVPMatrix"].write(struct.pack("16f", *(int(i % 5 == 0) for i in range(16))))
    vao = ctx.vertex_array(program, [(quad, "2f 2f 4f", "a_position", "a_texCoord", "a_color")])
    vao.render(gl.TRIANGLE_STRIP)
    result = target.read(components=4)
    assert result[16:] == pixels[16:], skin
    assert (result[12:16] != pixels[12:16]) == (skin == "FRAME"), skin
    for i in (0, 4, 8):
        r, g, b, a = result[i:i+4]
        assert a == 255
        assert (r > g > b if skin == "TITLE" else b > r > g), skin
    print(skin, "passed")

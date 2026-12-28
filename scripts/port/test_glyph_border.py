"""A grown glyph has its transparent border on every build (FORK-123).

A smooth-sampled glyph is drawn on a quad half a texel larger than its texture
(gfx_dp_texture_rectangle in port/fast3d/gfx_pc.cpp), which is right only where everything
outside the texture is transparent. Desktop GL has GL_CLAMP_TO_BORDER for that. WebGL 2 and
tvOS's OpenGL ES 3.0 do not: they clamp to the edge, and the shader fades the sample out past the
texture (port/web/sampler.glsl). tvOS once had the clamp without the shader, so a glyph's outer
row of texels was repeated past it: a dark dot under each Enhanced digit.

So the wrap falls back to the edge only under GE_SHADER_BORDER, every piece of the shader border
is compiled under it, and it is defined for the builds without the border clamp.

On tvOS only a program that draws a grown glyph carries the border (GE_BORDER_PROGRAMS,
SHADER_OPT_TEX_BORDER): in every program its arithmetic cost the Apple TV up to 7 % of a frame.
Those programs are in tools/shaders_base.txt so tvOS compiles them while loading; a build without
them must not compile a second copy of each plain program from that list, and the option's bit
must stay its own.
"""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
BACKEND = ROOT / "port" / "fast3d" / "gfx_opengl.cpp"
# Upstream 1.1.0 broke gfx_pc.cpp up (FORK-148): the frontend is these files, the shader prewarm's
# reader is in gfx_combiner.inl and the shaders' text is written by gfx_cc_glsl.cpp.
FAST3D = ROOT / "port" / "fast3d"
FRONTEND_FILES = sorted([FAST3D / "gfx_pc.cpp", FAST3D / "gfx_pc_internal.h", FAST3D / "gfx_cc_glsl.cpp",
                         *FAST3D.glob("gfx_*.inl")])
FRONTEND = FAST3D / "gfx_combiner.inl"
GUARD_HEADER = ROOT / "port" / "web" / "sampler.h"
GUARD = "GE_SHADER_BORDER"
DIRECTIVE = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")
BORDER_CASE = re.compile(r"^\s*case 0x10:")
NEXT_CASE = re.compile(r"^\s*(?:case\b|default:|\}\s*$)")
PIECE = re.compile(r"\bportWebSampler\w+\s*\(|\bweb_border_locations\b|\bmidasWebSamplerSource\b"
                   r"|\bgfx_opengl_web_sampler_\w+\s*\(")
OPTIONS_HEADER = ROOT / "port" / "fast3d" / "gfx_cc.h"
PREWARM_LIST = ROOT / "tools" / "shaders_base.txt"
BORDER_OPTION = "SHADER_OPT_TEX_BORDER"
PROGRAMS_GUARD = "GE_BORDER_PROGRAMS"
OPTION = re.compile(r"^#define\s+(SHADER_OPT_\w+)\s+\(1u?\s*<<\s*(\d+)\)", re.MULTILINE)
PREWARM_READ = re.compile(r'fscanf\(f, "%llx %x"')
DEFINITION = re.compile(r"^\s*#\s*if\s+defined\(__EMSCRIPTEN__\)\s*\|\|\s*\(defined\(__APPLE__\)\s*&&\s*TARGET_OS_TV\)\s*\n"
                        r"\s*#\s*define\s+GE_SHADER_BORDER\b", re.MULTILINE)


def guarded_lines(text: str):
    """(line number, line, the conditions it is compiled under) for each line of TEXT that is not a
    conditional directive. A condition is its directive's text: 'ifdef X', 'else of ifdef X'."""
    stack = []
    for number, line in enumerate(text.splitlines(), start=1):
        match = DIRECTIVE.match(line)
        if match is None:
            yield number, line, tuple(stack)
            continue
        kind, rest = match.group(1), match.group(2).split("/*")[0].strip()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append(f"{kind} {rest}")
        elif kind == "elif":
            stack[-1] = f"elif {rest} after {stack[-1]}"
        elif kind == "else":
            stack[-1] = f"else of {stack[-1]}"
        elif stack:
            stack.pop()


def under_guard(conditions) -> bool:
    """Whether a line under CONDITIONS is compiled only where GE_SHADER_BORDER is defined."""
    return f"ifdef {GUARD}" in conditions


def border_wrap_returns(text: str) -> list:
    """(line number, the wrap returned, its conditions) for each return in the grown glyph's case of
    gfx_cm_to_opengl."""
    found, inside = [], False
    for number, line, conditions in guarded_lines(text):
        if BORDER_CASE.match(line):
            inside = True
            continue
        if not inside:
            continue
        if NEXT_CASE.match(line):
            break
        match = re.search(r"\breturn\s+(GL_\w+)", line)
        if match:
            found.append((number, match.group(1), conditions))
    return found


def unguarded_pieces(path: Path, text: str) -> list:
    """Each line of TEXT that names a piece of the shader border outside GE_SHADER_BORDER."""
    return [f"{path.relative_to(ROOT)}:{number}: {line.strip()}"
            for number, line, conditions in guarded_lines(text)
            if PIECE.search(line) and not under_guard(conditions)]


def option_bits(text: str) -> dict:
    """Each SHADER_OPT_ name in TEXT with the bit it is defined as."""
    return {name: int(bit) for name, bit in OPTION.findall(text)}


def prewarm_skips(text: str) -> list:
    """The conditions of each line of TEXT, in the function that reads the prewarm lists, that
    passes over an id carrying the border option."""
    lines = list(guarded_lines(text))
    reads = [index for index, (_number, line, _conditions) in enumerate(lines) if PREWARM_READ.search(line)]
    if not reads:
        return []
    body = lines[reads[0]:reads[0] + 12]
    return [conditions for _number, line, conditions in body if BORDER_OPTION in line and "continue" in line]


class GlyphBorder(unittest.TestCase):
    def test_the_wrap_falls_back_to_the_edge_only_with_the_shader_border(self):
        # Arrange
        text = BACKEND.read_text(encoding="utf-8")
        # Act
        returns = border_wrap_returns(text)
        bare = [f"{BACKEND.relative_to(ROOT)}:{number}: returns GL_CLAMP_TO_EDGE under {conditions or 'no guard'}"
                for number, wrap, conditions in returns if wrap == "GL_CLAMP_TO_EDGE" and not under_guard(conditions)]
        # Assert
        self.assertEqual(bare, [])

    def test_the_grown_glyph_case_names_both_wraps(self):
        # Arrange
        text = BACKEND.read_text(encoding="utf-8")
        # Act
        wraps = sorted({wrap for _number, wrap, _conditions in border_wrap_returns(text)})
        # Assert
        self.assertEqual(wraps, ["GL_CLAMP_TO_BORDER", "GL_CLAMP_TO_EDGE"])

    def test_every_piece_of_the_shader_border_is_under_its_guard(self):
        # Arrange
        found = []
        # Act
        for path in (BACKEND, *FRONTEND_FILES):
            found += unguarded_pieces(path, path.read_text(encoding="utf-8"))
        # Assert
        self.assertEqual(found, [])

    def test_the_guard_is_defined_for_the_browser_and_for_tvos(self):
        # Arrange
        text = GUARD_HEADER.read_text(encoding="utf-8")
        # Act
        defined = DEFINITION.search(text)
        # Assert
        self.assertIsNotNone(defined, f"{GUARD_HEADER.relative_to(ROOT)} does not define {GUARD} for both")

    def test_the_border_option_shares_its_bit_with_no_other(self):
        # Arrange
        bits = option_bits(OPTIONS_HEADER.read_text(encoding="utf-8"))
        # Act
        sharing = [name for name, bit in bits.items() if bit == bits.get(BORDER_OPTION) and name != BORDER_OPTION]
        # Assert
        self.assertIn(BORDER_OPTION, bits)
        self.assertEqual(sharing, [])

    def test_the_prewarm_list_holds_grown_glyph_programs(self):
        # Arrange
        bit = option_bits(OPTIONS_HEADER.read_text(encoding="utf-8"))[BORDER_OPTION]
        # Act
        ids = [int(line.split()[1], 16) for line in PREWARM_LIST.read_text(encoding="utf-8").splitlines() if line]
        # Assert
        self.assertTrue(any(options >> bit & 1 for options in ids), "no grown-glyph program is compiled ahead on tvOS")

    def test_a_build_without_glyph_programs_skips_them_in_the_prewarm_list(self):
        # Arrange
        text = FRONTEND.read_text(encoding="utf-8")
        # Act
        skips = prewarm_skips(text)
        # Assert
        self.assertEqual(skips, [(f"ifndef {PROGRAMS_GUARD}",)])

    def test_an_edge_fallback_under_another_guard_is_found(self):
        # Arrange
        text = ("switch (val) {\n    case 0x10:\n#ifdef GE_SHADER_BORDER\n        return GL_CLAMP_TO_EDGE;\n"
                "#elif defined(__APPLE__) && TARGET_OS_TV\n        return GL_CLAMP_TO_EDGE;\n#else\n"
                "        return GL_CLAMP_TO_BORDER;\n#endif\n    case 1:\n        return GL_REPEAT;\n}\n")
        # Act
        returns = border_wrap_returns(text)
        # Assert
        self.assertEqual([(wrap, under_guard(conditions)) for _number, wrap, conditions in returns],
                         [("GL_CLAMP_TO_EDGE", True), ("GL_CLAMP_TO_EDGE", False), ("GL_CLAMP_TO_BORDER", False)])


if __name__ == "__main__":
    unittest.main()

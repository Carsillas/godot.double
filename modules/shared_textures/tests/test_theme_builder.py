import unittest
from pathlib import Path

from modules.shared_textures.possessions_theme_builders import compile_theme


class ThemeBuilderTests(unittest.TestCase):
    def test_source_theme_has_no_fonts(self):
        source = Path(__file__).resolve().parents[1] / "theme" / "PossessionsTheme.tres"
        text = source.read_text()
        self.assertNotIn("FontFile", text)
        self.assertNotIn("/fonts/", text)
        self.assertNotIn("default_font =", text)
        compiled = compile_theme(text)
        self.assertIn("SharedTexture", compiled)
        self.assertIn('"Panel/styles/panel"', compiled)
        self.assertNotIn("p_font", compiled)

    def test_font_embedding_is_not_supported(self):
        with self.assertRaises(ValueError):
            compile_theme('[ext_resource type="FontFile" path="res://licensed.ttf" id="font"]')

    def test_unsupported_values_fail_build(self):
        with self.assertRaises(ValueError):
            compile_theme("[resource]\nLineEdit/font_sizes/font_size = invalid()")

"""Button row: the ESPHome side. Besides what every plugin does here, it gives the tile the names of the icons this
screen has: Tessera's set and the ones a person added under Screen settings, Icons. Those are glyphs of the screen's
icon font, so the font of this very build is read, and mdi.json (every Material Design icon) names its glyphs."""
import json
from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display
from esphome.const import CONF_GLYPHS, CONF_ID
from esphome.core import CORE

# The core component every Tessera screen has; the plugin API lives in it.
DEPENDENCIES = ["smart_display"]

HERE = Path(__file__).parent
ICON_FONT = "materialdesign_icons"  # the font behind tessera::Font::ICON

button_row_ns = cg.esphome_ns.namespace("button_row")
ButtonRow = button_row_ns.class_("ButtonRow", cg.Component)

# True in every build of a screen, by its default. The Tessera app's editor reads to_code and plugin.yaml without running
# ESPHome, so there it is not set and add_icons is left out: the editor's build knows no names but Tessera's own
# (button_row.cpp, "the editor").
CONF_SCREEN_ICONS = "screen_icons"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(ButtonRow),
        cv.Optional(CONF_SCREEN_ICONS, default=True): cv.boolean,
    }
).extend(cv.COMPONENT_SCHEMA)


def icons_on_screen():
    """[(name, codepoint)] of every icon in this screen's icon font."""
    glyphs = set()
    for font in CORE.config.get("font") or []:
        if str(font[CONF_ID]) == ICON_FONT:
            glyphs = {ord(char) for text in font.get(CONF_GLYPHS) or [] for char in text}
    names = json.loads((HERE / "mdi.json").read_text(encoding="utf-8"))
    return [(name, int(code, 16)) for name, code in names.items() if int(code, 16) in glyphs]


def add_icons(var):
    """Gives the plugin the table of icons_on_screen()."""
    icons = icons_on_screen()
    if not icons:
        raise cv.Invalid(f"button_row: no icons found in the screen's font {ICON_FONT}")
    rows = ", ".join(f"{{{cg.safe_exp(name)}, 0x{code:X}}}" for name, code in icons)
    cg.add_global(cg.RawStatement(f"static constexpr esphome::button_row::NamedIcon BUTTON_ROW_ICONS[] = {{{rows}}};"))
    cg.add(var.set_icons(cg.RawExpression("BUTTON_ROW_ICONS"), len(icons)))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    if config.get(CONF_SCREEN_ICONS):
        add_icons(var)

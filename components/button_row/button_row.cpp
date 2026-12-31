#include "button_row.h"
#include "esphome/core/log.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#ifdef __EMSCRIPTEN__
#include "tile_icon_names.h"  // the editor of the Tessera app: Tessera's own icons, which its fonts have
#endif

namespace esphome::button_row {

namespace ui = tessera::ui;
using tessera::Font;

static const char *const TAG = "button_row";

// A list's texts come in at most 48 bytes, so an option this long may have been cut on its way. Its key shows, but
// Home Assistant would not know the option by it.
static constexpr size_t CUT_AT = 46;

static void copy(char *to, size_t size, const char *from) { std::snprintf(to, size, "%s", from ? from : ""); }

// ---- the plugin ----

void ButtonRow::setup() {
  add_tile("row", [this]() { return new RowTile(this); });
  add_tile("pair", [this]() { return new EntitiesTile(this, 2); });
  add_tile("own", [this]() { return new EntitiesTile(this, 4); });
}

// Tessera's Icons page shows a name without its dashes ("microsoft xbox"), and a phone's keyboard starts with a capital,
// so a name is compared by its words: any run of spaces, dashes and underscores is one dash, in any case.
uint32_t ButtonRow::icon(const char *name) const {
  if (!name) return 0;
  char plain[68];  // a text option is 64 characters at most
  size_t length = 0;
  bool dash = false;
  for (; *name && length < sizeof(plain) - 2; ++name) {
    char c = *name;
    if (c == ' ' || c == '-' || c == '_') {
      dash = length > 0;
      continue;
    }
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (dash) plain[length++] = '-';
    dash = false;
    plain[length++] = c;
  }
  plain[length] = 0;
  const char *wanted = plain;
  if (std::strncmp(wanted, "mdi:", 4) == 0) wanted += 4;
  if (*wanted == '-') ++wanted;  // "mdi: sofa"
  if (!*wanted) return 0;
  for (size_t i = 0; i < icon_count_; ++i)
    if (std::strcmp(icons_[i].name, wanted) == 0) return icons_[i].codepoint;
#ifdef __EMSCRIPTEN__
  for (const auto &named : tile_icon::NAMES)
    if (std::strcmp(named.name, wanted) == 0) return named.codepoint;
#endif
  return 0;
}

// ---- create: every part once, hidden until the entity says how many keys there are ----

// The icon of a key: the name typed for it, else the first of the four lists with a choice. 0 for none.
uint32_t KeysTile::chosen_icon(const tessera::TileContext &c, int key) const {
  char id[12];
  std::snprintf(id, sizeof(id), "icon_%d_own", key + 1);
  const char *own = c.options[id] | "";
  if (*own) {
    const uint32_t codepoint = plugin_->icon(own);
    if (codepoint) return codepoint;
    ESP_LOGW(TAG, "This screen has no icon \"%s\": add it under Screen settings, Icons", own);
  }
  for (char list = 'a'; list <= 'd'; ++list) {
    std::snprintf(id, sizeof(id), "icon_%d_%c", key + 1, list);
    const uint32_t codepoint = plugin_->icon(c.options[id] | "");  // "none" is no icon's name
    if (codepoint) return codepoint;
  }
  return 0;
}

void KeysTile::create(const tessera::TileContext &c) {
  width_ = c.width;
  height_ = c.height;
  show_labels_ = c.options["show_labels"] | true;
  read(c);

  for (int i = 0; i < most_; ++i) {
    Key &k = keys_[i];
    k.block = ui::block(c.parent, theme::BUTTON);
    ui::takes_taps(k.block);
    if (const uint32_t codepoint = chosen_icon(c, i)) {
      k.icon = ui::label(k.block, Font::ICON, theme::INK);
      lv_obj_set_style_text_align(k.icon, LV_TEXT_ALIGN_CENTER, 0);
      ui::set_text(k.icon, ui::icon(codepoint));
    }
    k.label = two_lines_ ? ui::text(k.block, Font::BODY, theme::INK) : ui::label(k.block, Font::BODY, theme::INK);
    lv_obj_set_style_text_align(k.label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_add_flag(k.block, LV_OBJ_FLAG_HIDDEN);
  }

  note_ = ui::text(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_size(note_, width_, std::min(height_, 2 * ui::line_height(Font::BODY)));
  lv_obj_set_style_text_align(note_, LV_TEXT_ALIGN_CENTER, 0);
  paint();
}

// ---- layout: equal keys in one row; every key has the same look, so their icons and words stand on one line ----

void KeysTile::show(const char *note) {
  notice_ = note;
  int count = 0, mask = 0;
  for (int i = 0; i < most_; ++i) {
    if (!keys_[i].shown) continue;
    ++count;
    mask |= 1 << i;
  }
  if (!note && count > 0) {
    const int room = (width_ - (count - 1) * ui::px(ui::large() ? 8 : 5)) / count - 2 * ui::px(3);
    bool two = false;
    for (int i = 0; two_lines_ && i < most_; ++i)
      two = two || (keys_[i].shown && ui::text_width(keys_[i].words, Font::BODY) > room);
    const int wanted = mask | (two ? 1 << MAX_KEYS : 0);
    if (wanted != laid_out_) layout(count, two);
    laid_out_ = wanted;
  }
  paint();
}

void KeysTile::layout(int count, bool two) {
  const int gap = ui::px(ui::large() ? 8 : 5), pad = ui::px(3), line = ui::line_height(Font::BODY);
  key_width_ = (width_ - (count - 1) * gap) / count;

  // Icon over words where both fit, with the smaller icon if need be; on a lower tile the icon alone. Words that need two
  // lines get them where the icon leaves the room, also beside the smaller icon.
  bool over = show_labels_;
  Font icon_font = Font::ICON;
  int lines = two ? 2 : 1;
  if (over) {
    const int large = ui::line_height(Font::ICON), small = ui::line_height(Font::ICON_SMALL);
    if (large + lines * line + 2 * pad > height_) {
      icon_font = Font::ICON_SMALL;
      if (small + lines * line > height_) {
        lines = 1;
        if (large + line + 2 * pad <= height_) icon_font = Font::ICON;
      }
      over = ui::line_height(icon_font) + lines * line <= height_;
    }
  }
  if (!over) icon_font = ui::line_height(Font::ICON) <= height_ ? Font::ICON : Font::ICON_SMALL;
  const int icon_height = ui::line_height(icon_font);

  int place = 0;
  for (int i = 0; i < most_; ++i) {
    Key &k = keys_[i];
    if (!k.shown) continue;
    k.x = place++ * (key_width_ + gap);
    lv_obj_set_pos(k.block, k.x, 0);
    lv_obj_set_size(k.block, key_width_, height_);
    const int room = key_width_ - 2 * pad;
    lv_obj_set_width(k.label, room);
    if (k.icon == nullptr) {  // no icon: always its words
      const int own = two && 2 * line <= height_ && ui::text_width(k.words, Font::BODY) > room ? 2 : 1;
      if (two_lines_) lv_obj_set_height(k.label, own * line);
      lv_obj_set_pos(k.label, pad, (height_ - own * line) / 2);
      continue;
    }
    if (two_lines_) lv_obj_set_height(k.label, lines * line);
    ui::set_font(k.icon, icon_font);
    lv_obj_set_width(k.icon, key_width_);
    const int top = (height_ - icon_height - (over ? lines * line : 0)) / 2;
    lv_obj_set_pos(k.icon, 0, top);
    lv_obj_set_pos(k.label, pad, top + icon_height);
    if (over) lv_obj_remove_flag(k.label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(k.label, LV_OBJ_FLAG_HIDDEN);
  }
}

// ---- paint: what the keys show now; ui::set_* change a property only when it differs ----

void KeysTile::paint() {
  if (notice_) {
    const std::string words = plugin_->text(notice_);
    const int line = ui::line_height(Font::BODY);
    const int high = ui::text_width(words, Font::BODY) > width_ ? std::min(height_, 2 * line) : line;
    lv_obj_set_height(note_, high);
    lv_obj_set_pos(note_, 0, (height_ - high) / 2);
    ui::set_text(note_, words);
    ui::set_color(note_, theme::MUTED);
    lv_obj_remove_flag(note_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(note_, LV_OBJ_FLAG_HIDDEN);
  }
  for (int i = 0; i < most_; ++i) {
    Key &k = keys_[i];
    if (notice_ || !k.shown) {
      lv_obj_add_flag(k.block, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_remove_flag(k.block, LV_OBJ_FLAG_HIDDEN);
    ui::set_fill(k.block, tessera::Tone::NORMAL, k.active ? theme::ACCENT : theme::BUTTON);
    const theme::Role ink = k.active ? theme::ON_ACCENT : k.usable ? theme::INK : theme::MUTED;
    ui::set_text(k.label, k.words);
    ui::set_color(k.label, ink);
    if (k.icon) ui::set_color(k.icon, ink);
  }
}

// ---- taps ----

// The key under the finger, over the tile's whole height; a tap in the gap between two keys is nobody's.
int KeysTile::key_under_finger() const {
  if (notice_) return -1;
  const int x = tessera::tap_point().x;
  for (int i = 0; i < most_; ++i)
    if (keys_[i].shown && x >= keys_[i].x && x < keys_[i].x + key_width_) return i;
  return -1;
}

void KeysTile::on_tap() {
  const int i = key_under_finger();
  if (i >= 0 && keys_[i].usable) tapped(i);
}

// ---- a key per option of one entity ----

void RowTile::read(const tessera::TileContext &c) { entity_ = roomy::text(std::string(c.entity ? c.entity : "")); }

// The entity as Home Assistant has it, and at once after a tap (tessera::wish).
void RowTile::on_state(JsonObjectConst data) {
  const char *state = data["state"] | "";
  const bool chosen = !entity_.empty() && data["state"].is<const char *>();
  const bool available = chosen && std::strcmp(state, "unavailable") != 0;

  int count = 0;
  for (JsonVariantConst item : data["attributes"]["options"].as<JsonArrayConst>()) {
    const char *option = item | "";
    if (!*option) continue;
    if (count == MAX_KEYS) break;  // the row has room for four; the README says so
    Key &k = keys_[count++];
    copy(k.words, sizeof(k.words), option);
    const bool whole = std::strlen(option) < CUT_AT;
    k.shown = true;
    k.usable = available && whole;
    // An option that came cut still lights: its start is the state's.
    k.active = available && (whole ? std::strcmp(option, state) == 0 : std::strncmp(option, state, CUT_AT - 6) == 0);
  }
  for (int i = count; i < MAX_KEYS; ++i) keys_[i].shown = false;
  show(!chosen ? "choose_entity" : count > 0 ? nullptr : available ? "no_options" : "unavailable");
}

void RowTile::tapped(int key) {
  // The new option comes back in on_state at once, and the old one if Home Assistant refuses it.
  if (!tessera::wish(roomy::plain(entity_), tessera::Wish::OPTION, keys_[key].words))
    ESP_LOGW(TAG, "%s was not sent to %s", keys_[key].words, entity_.c_str());
}

// ---- a key per entity ----

void EntitiesTile::read(const tessera::TileContext &c) {
  char id[12];
  for (int i = 0; i < most_; ++i) {
    std::snprintf(id, sizeof(id), "entity_%d", i + 1);
    entities_[i] = roomy::text(std::string(c.options[id] | ""));
    std::snprintf(id, sizeof(id), "name_%d", i + 1);
    names_[i] = roomy::text(std::string(c.options[id] | ""));
  }
}

void EntitiesTile::on_state(JsonObjectConst data) {
  char id[12];
  bool any = false;
  for (int i = 0; i < most_; ++i) {
    Key &k = keys_[i];
    std::snprintf(id, sizeof(id), "entity_%d", i + 1);
    const JsonObjectConst entity = data["entities"][id];
    const char *state = entity["state"] | "";
    k.shown = !entities_[i].empty() && *state;  // a button without an entity leaves its room to the others
    if (!k.shown) continue;
    any = true;
    copy(k.words, sizeof(k.words), names_[i].empty() ? entity["name"] | entities_[i].c_str() : names_[i].c_str());
    k.usable = std::strcmp(state, "unavailable") != 0;
    // A script is on while it runs. A scene's and a button's state is the moment it was last used: never lit.
    k.active = std::strcmp(state, "on") == 0;
  }
  show(any ? nullptr : "choose_entities");
}

const char *EntitiesTile::starter(const std::string &entity) {
  if (entity.rfind("scene.", 0) == 0) return "scene.turn_on";
  if (entity.rfind("script.", 0) == 0) return "script.turn_on";
  if (entity.rfind("button.", 0) == 0) return "button.press";
  if (entity.rfind("input_button.", 0) == 0) return "input_button.press";
  return nullptr;
}

bool EntitiesTile::tap_repeats() {
  const int i = key_under_finger();
  return i >= 0 && starter(roomy::plain(entities_[i])) == nullptr;
}

void EntitiesTile::tapped(int key) {
  const std::string entity = roomy::plain(entities_[key]);
  const char *start = starter(entity);
  const bool sent = start ? tessera::action(start, entity)
                          : tessera::wish(entity, tessera::Wish::ON_OFF, keys_[key].active ? "off" : "on");
  if (!sent) ESP_LOGW(TAG, "The tap was not sent to %s", entity.c_str());
}

}  // namespace esphome::button_row

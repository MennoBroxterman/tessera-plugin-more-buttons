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
uint32_t RowTile::chosen_icon(const tessera::TileContext &c, int key) const {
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

void RowTile::create(const tessera::TileContext &c) {
  width_ = c.width;
  height_ = c.height;
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  show_labels_ = c.options["show_labels"] | true;

  for (int i = 0; i < MAX_KEYS; ++i) {
    Key &k = keys_[i];
    k.block = ui::block(c.parent, theme::BUTTON);
    ui::takes_taps(k.block);
    if (const uint32_t codepoint = chosen_icon(c, i)) {
      k.icon = ui::label(k.block, Font::ICON, theme::INK);
      lv_obj_set_style_text_align(k.icon, LV_TEXT_ALIGN_CENTER, 0);
      ui::set_text(k.icon, ui::icon(codepoint));
    }
    k.label = ui::label(k.block, Font::BODY, theme::INK);
    lv_obj_set_style_text_align(k.label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_add_flag(k.block, LV_OBJ_FLAG_HIDDEN);
  }

  note_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_width(note_, width_);
  lv_obj_set_style_text_align(note_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(note_, 0, (height_ - ui::line_height(Font::BODY)) / 2);
  paint();
}

// ---- on_state: the entity as Home Assistant has it, and at once after a tap (tessera::wish) ----

void RowTile::on_state(JsonObjectConst data) {
  const char *state = data["state"] | "";
  chosen_ = !entity_.empty() && data["state"].is<const char *>();
  available_ = chosen_ && std::strcmp(state, "unavailable") != 0;
  copy(state_, sizeof(state_), state);

  count_ = 0;
  for (JsonVariantConst item : data["attributes"]["options"].as<JsonArrayConst>()) {
    const char *option = item | "";
    if (!*option) continue;
    if (count_ == MAX_KEYS) break;  // the row has room for four; the README says so
    Key &k = keys_[count_++];
    copy(k.option, sizeof(k.option), option);
    k.whole = std::strlen(option) < CUT_AT;
  }
  if (count_ > 0 && count_ != laid_out_) layout();
  paint();
}

// ---- layout: equal keys in one row; every key has the same look, so their icons and words stand on one line ----

void RowTile::layout() {
  laid_out_ = count_;
  const int gap = ui::px(ui::large() ? 8 : 5), pad = ui::px(3);
  key_width_ = (width_ - (count_ - 1) * gap) / count_;

  const int words = ui::line_height(Font::BODY);
  // Icon over words where both fit, with the smaller icon if need be; on a lower tile the icon alone.
  bool over = show_labels_;
  Font icon_font = Font::ICON;
  if (over && ui::line_height(Font::ICON) + words + 2 * pad > height_) {
    icon_font = Font::ICON_SMALL;
    over = ui::line_height(Font::ICON_SMALL) + words <= height_;
  }
  if (!over) icon_font = ui::line_height(Font::ICON) <= height_ ? Font::ICON : Font::ICON_SMALL;
  const int icon_height = ui::line_height(icon_font);

  for (int i = 0; i < count_; ++i) {
    Key &k = keys_[i];
    k.x = i * (key_width_ + gap);
    lv_obj_set_pos(k.block, k.x, 0);
    lv_obj_set_size(k.block, key_width_, height_);
    lv_obj_set_width(k.label, key_width_ - 2 * pad);
    if (k.icon == nullptr) {
      lv_obj_set_pos(k.label, pad, (height_ - words) / 2);  // no icon: always its words
      continue;
    }
    ui::set_font(k.icon, icon_font);
    lv_obj_set_width(k.icon, key_width_);
    const int top = (height_ - icon_height - (over ? words : 0)) / 2;
    lv_obj_set_pos(k.icon, 0, top);
    lv_obj_set_pos(k.label, pad, top + icon_height);
    if (over) lv_obj_remove_flag(k.label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(k.label, LV_OBJ_FLAG_HIDDEN);
  }
}

// ---- paint: what the keys show now; ui::set_* change a property only when it differs ----

void RowTile::paint() {
  const char *note = !chosen_ ? "choose_entity" : count_ > 0 ? nullptr : available_ ? "no_options" : "unavailable";
  if (note) {
    ui::set_text(note_, plugin_->text(note));
    ui::set_color(note_, theme::MUTED);
    lv_obj_remove_flag(note_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(note_, LV_OBJ_FLAG_HIDDEN);
  }
  for (int i = 0; i < MAX_KEYS; ++i) {
    Key &k = keys_[i];
    if (note || i >= count_) {
      lv_obj_add_flag(k.block, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_remove_flag(k.block, LV_OBJ_FLAG_HIDDEN);
    // An option that came cut still lights: its start is the state's.
    const bool active = available_ && (k.whole ? std::strcmp(k.option, state_) == 0
                                               : std::strncmp(k.option, state_, CUT_AT - 6) == 0);
    ui::set_fill(k.block, tessera::Tone::NORMAL, active ? theme::ACCENT : theme::BUTTON);
    const theme::Role ink = active ? theme::ON_ACCENT : available_ && k.whole ? theme::INK : theme::MUTED;
    ui::set_text(k.label, k.option);
    ui::set_color(k.label, ink);
    if (k.icon) ui::set_color(k.icon, ink);
  }
}

// ---- taps ----

// The key under x, the tile's whole height; a tap in the gap between two keys is nobody's.
int RowTile::key_at(int x) const {
  for (int i = 0; i < count_; ++i)
    if (x >= keys_[i].x && x < keys_[i].x + key_width_) return i;
  return -1;
}

void RowTile::on_tap() {
  if (!available_) return;
  const int i = key_at(tessera::tap_point().x);
  if (i < 0 || !keys_[i].whole) return;
  // The new option comes back in on_state at once, and the old one if Home Assistant refuses it.
  if (!tessera::wish(roomy::plain(entity_), tessera::Wish::OPTION, keys_[i].option))
    ESP_LOGW(TAG, "%s was not sent to %s", keys_[i].option, entity_.c_str());
}

}  // namespace esphome::button_row

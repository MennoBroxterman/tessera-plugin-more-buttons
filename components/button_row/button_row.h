#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::button_row {

// An icon of this screen by its Material Design Icons name; the table is made at the build (__init__.py).
struct NamedIcon {
  const char *name;
  uint32_t codepoint;
};

// The plugin: an ESPHome component and a tessera::Plugin. It registers its tile type in setup().
class ButtonRow : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_icons(const NamedIcon *icons, size_t count) {
    icons_ = icons;
    icon_count_ = count;
  }
  // The codepoint of an icon this screen has, 0 for any other name. Takes "sofa-outline", "Sofa outline" and
  // "mdi:sofa-outline".
  uint32_t icon(const char *name) const;

 protected:
  const NamedIcon *icons_{};
  size_t icon_count_ = 0;
};

// The tile: a key for each of the first four options of an input_select or a select, in one row, the current one lit.
class RowTile : public tessera::Tile {
 public:
  static constexpr int MAX_KEYS = 4;

  explicit RowTile(const ButtonRow *plugin) : plugin_(plugin) {}
  void create(const tessera::TileContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override { paint(); }
  void on_tap() override;
  bool tap_repeats() override { return key_at(tessera::tap_point().x) >= 0; }

 private:
  struct Key {
    lv_obj_t *block{};
    lv_obj_t *icon{};  // only for a key with an icon
    lv_obj_t *label{};
    int x = 0;
    char option[52] = "";
    bool whole = false;  // the option came whole, so it can be chosen
  };

  uint32_t chosen_icon(const tessera::TileContext &c, int key) const;
  void layout();
  void paint();
  int key_at(int x) const;

  const ButtonRow *plugin_;
  tessera::Text entity_;
  int width_ = 0, height_ = 0, key_width_ = 0;
  bool show_labels_ = true;
  bool available_ = false, chosen_ = false;  // the entity has a state; an entity was chosen at all
  char state_[52] = "";
  int count_ = 0, laid_out_ = 0;  // keys the entity has options for, and keys the layout is for
  Key keys_[MAX_KEYS];
  lv_obj_t *note_{};
};

}  // namespace esphome::button_row

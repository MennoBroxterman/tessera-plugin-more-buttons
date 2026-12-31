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

// What the three tiles share: up to four keys in one row, each with an icon and words, on or off.
class KeysTile : public tessera::Tile {
 public:
  static constexpr int MAX_KEYS = 4;

  void create(const tessera::TileContext &c) override;
  void on_theme() override { paint(); }
  void on_tap() override;

 protected:
  // `keys`: how many keys the tile has at most. `two_lines`: words that are too long for a key take a second line.
  KeysTile(const ButtonRow *plugin, int keys, bool two_lines) : plugin_(plugin), most_(keys), two_lines_(two_lines) {}
  virtual void read(const tessera::TileContext &c) = 0;  // the tile's own options, in create()
  virtual void tapped(int key) = 0;                       // a tap on a key that is usable

  struct Key {
    lv_obj_t *block{};
    lv_obj_t *icon{};  // only for a key with an icon
    lv_obj_t *label{};
    int x = 0;
    char words[52] = "";
    bool shown = false, active = false, usable = false;
  };

  uint32_t chosen_icon(const tessera::TileContext &c, int key) const;
  void show(const char *note);  // after the keys were set: the keys, or a text of the plugin in their place
  void layout(int count, bool two);
  void paint();
  int key_under_finger() const;

  const ButtonRow *plugin_;
  const int most_;
  const bool two_lines_;
  bool show_labels_ = true;
  int width_ = 0, height_ = 0, key_width_ = 0;
  int laid_out_ = -1;  // which keys, and how many lines, the layout is for
  const char *notice_ = "choose_entity";
  Key keys_[MAX_KEYS];
  lv_obj_t *note_{};
};

// A key for each of the first four options of an input_select or a select, the current one lit.
class RowTile : public KeysTile {
 public:
  explicit RowTile(const ButtonRow *plugin) : KeysTile(plugin, MAX_KEYS, false) {}
  void on_state(JsonObjectConst data) override;
  bool tap_repeats() override { return key_under_finger() >= 0; }

 protected:
  void read(const tessera::TileContext &c) override;
  void tapped(int key) override;
  tessera::Text entity_;
};

// A key for each entity a person chose: it lights while the entity is on; a tap turns it on or off, or starts it.
class EntitiesTile : public KeysTile {
 public:
  EntitiesTile(const ButtonRow *plugin, int keys) : KeysTile(plugin, keys, true) {}
  void on_state(JsonObjectConst data) override;
  // Only for what a tap turns on and off: a scene or a script that a finger's bounce starts twice is no help.
  bool tap_repeats() override;

 protected:
  void read(const tessera::TileContext &c) override;
  void tapped(int key) override;
  // What a tap does: the action that starts the entity, or nullptr for one that is turned on and off.
  static const char *starter(const std::string &entity);
  tessera::Text entities_[MAX_KEYS], names_[MAX_KEYS];
};

}  // namespace esphome::button_row

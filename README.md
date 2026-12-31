# 3 or 4 buttons tile

See every choice at a glance and switch with one tap. This plugin turns a Home Assistant dropdown (an `input_select` or
`select`) into a tile with three or four buttons, each with its own icon, on your
[Tessera](https://github.com/MaxGramser/homeassistant_espscreen) screen. On a 4-inch screen the tile fills one full row.

![Three button rows on a 4-inch screen, dark](images/dark.png)

The plugin has three tiles:

| Tile | Room on the page | What a button does |
|---|---|---|
| **3 or 4 buttons tile** | Two columns, one row | One dropdown for the whole tile: a button for each option, the current one lit. |
| **2 buttons tile** | One ordinary button | An entity for each button. |
| **3 or 4 buttons tile, own entities** | Two columns, one row | An entity for each button. |

- **An icon for each button**: one of the 155 icons of Tessera's own picker, or a custom icon you added to the screen.
- **Always up to date**: when something changes elsewhere (an automation, the Home Assistant app), the screen follows.

A button with an entity of its own turns a light, switch, fan or on/off helper (`input_boolean`) on and off, and is lit
while it is on. It also starts a scene or a script and presses a `button` or `input_button`.

![The tiles with an entity for each button, on a 4-inch screen](images/entities.png)

## What you need

- A screen with a Tessera release that has plugin API 0.31 or later. The app says so when yours is older.
- For the tile of one dropdown: an `input_select` or `select` entity with three or four options. To make one, go in Home Assistant to **Settings,
  Devices & services, Helpers** and create a **Dropdown**.

## Set up

1. In the Tessera app, open **Plugins**, choose **Add with a link** and paste the link of this repository. Add the
   plugin to your screen.
2. In Layout, place one of the three tiles from the plugin library.
3. In the inspector, choose what the buttons do: your `input_select` or `select` as the tile's entity, or, on the other
   two tiles, an entity for each button.
4. Open **Button 1**, **Button 2** and so on, and choose an icon from one of the lists. On the tile of one dropdown the
   buttons are in the order of its options.
5. Build and install the screen.

## Options

| Option | What it does |
|---|---|
| Show the option names, Show the names | On by default. Off shows only the icons; a button without an icon keeps its name. Not on the tile of 3 or 4 entities, which has no room for more options. |
| Entity of button 1 to 4 | The two tiles with entities. A button without one is left out and the others share its room. |
| Name | The 2 buttons tile. Empty takes the name from Home Assistant. |
| The four lists of a button | Tessera's icons by subject. Choose from one list; with more than one chosen, the first counts. |
| Custom icon (name) | The name of an icon you added to the screen yourself. It goes before the lists. |

## Custom icons

Tessera has no icon picker for plugins yet, so an icon outside the lists goes by its name:

1. Add the icon under **Screen settings, Icons**. A screen with 4 MB of flash has no room for this.
2. Type its name as that page shows it, such as `microsoft xbox`, in **Custom icon (name)** of the button. With dashes
   (`microsoft-xbox`) works too.
3. Build and install the screen.

If the screen does not have an icon of that name, the button shows the icon from the lists, or only its words.

## Good to know

- In the Tessera app's page editor the buttons show only when the plugin was added from the Plugins page's community list.
  Added with a link, the editor shows a placeholder; the screen itself is the same.
- The page editor cannot draw custom icons: such a button shows its words there, and its icon on the screen.
- A dropdown with more than four options shows the first four.
- The tiles of 3 or 4 buttons need a page of at least two columns, so they do not fit a 4.3-inch screen standing up with
  one column. The 2 buttons tile does.
- An option of 46 characters or more shows, but cannot be chosen from the screen.

## Screens it was tried on

Only on Tessera's plugin bench so far, which runs the real firmware on a computer: the 2.8-inch CYD, the 4-inch Guition
and the 10-inch Guition. It was not on a real screen yet. Does it work on yours, or not? Tell me in an issue.

![Three button rows on a 4-inch screen, light](images/light.png)

## Credits

- The idea and parts of the approach come from [Select buttons](https://github.com/woldhek/tessera-plugin-select-buttons)
  by Anton Woldhek (MIT), which has up to six buttons and more sizes.
- The icon names come from [Material Design Icons](https://github.com/Templarian/MaterialDesign) by Pictogrammers
  (Apache 2.0).

This plugin has the [MIT license](LICENSE).

# Reef

Remember those live aquarium wallpapers on Windows PCs in the 2010s? You’d minimize a window and catch a little school of fish swimming past.

Reef brings that feeling to macOS and Linux. You start with seven tropical fish. Drop food anywhere on your desktop, watch the fry hatch, and see smaller fish dart into coral when a predator approaches. The aquarium runs locally.

[macOS](#macos) · [Linux](#linux) · [Feeding and care](#feeding-and-care) · [Performance](#background-performance) · [MIT license](LICENSE)

![An orca, reef shark, tropical fish and an octopus swimming between coral colonies](preview.png)

## First swim

On a Mac, right-click 🐠 to start feeding. On Linux, run `reef --feed-mode` while the aquarium is running. Click the water to drop food. Right-click again to return to work. Use **My fish** to check hunger and health.

**The reef stays alive behind other windows.** Hunger, breeding and hunting continue while the desktop is covered. Pause on macOS or quit on either platform before a long break. Reef saves after meals, purchases and life events, and every 30 active seconds.

## macOS

Install with Homebrew and launch Reef.

```sh
brew tap yungteff/reef
brew install --HEAD yungteff/reef/reef
reef
```

To build the app directly with Xcode Command Line Tools, run

```sh
git clone https://github.com/yungteff/homebrew-reef.git
cd homebrew-reef
make app
open Reef.app
```

A save lock prevents two running copies from writing to the same aquarium.

* Open **🐠 → Fish shop** for live previews, prices, population and purchases. Use **My fish** to view individual residents. Click a swimming fish on the desktop or in the window to see age, hunger, health, meal count and breeding status. If desktop clicks are intercepted by Finder or another window, select the fish in **My fish**.
* Click **🐠 → Feed anywhere**, right-click 🐠, or press **Control + Option + F** to bring the aquarium over your windows. Click anywhere in the water to drop the selected food, even on a fish. Right-click the water, click 🐠, or repeat the shortcut to return to work. Feeding mode ends automatically after 60 seconds without a click. The menu bar and Dock keep their normal controls.
* For a single serving, choose **🐠 → Drop one serving**, use **Food → Feed tank** in the window, or hold **Option** and click empty desktop space. The desktop shortcut and fish inspection use a mouse-down monitor and window bounds to avoid clicks through application windows. Normal clicks pass through.
* Use **Pause** or **Quit Reef** at the bottom of the window. Closing the window keeps the aquarium running. The wallpaper covers the primary display.
* Run `reef --window` for direct click feeding in a resizable window.
* The first upgrade from 0.2 backs up meal counts in `growth.v2.bak` next to the save. The tank is stored in `~/Library/Application Support/Reef/growth`.

To remove the Homebrew build, quit Reef and run `brew uninstall reef && brew untap yungteff/reef`. This preserves saves.

## Linux

Requires C++17, OpenGL 3.2 with GLX, X11 and Xext. On Debian or Ubuntu, run

```sh
git clone https://github.com/yungteff/homebrew-reef.git
cd homebrew-reef
sudo apt install build-essential libgl-dev libx11-dev libxext-dev
make
make test
make install PREFIX="$HOME/.local"
"$HOME/.local/bin/reef" &
```

On X11 the default is a click-through desktop window. Bind `reef --feed-mode` to a keyboard shortcut to bring the tank over other windows and click anywhere to feed. Right-click or run the command again to finish. Feeding mode also ends after 60 seconds of inactivity. In window mode press F to toggle feeding. From another terminal run `~/.local/bin/reef --feed` to drop food or `~/.local/bin/reef --quit` to exit. You can bind the feed command to a desktop shortcut. Some desktop environments draw an opaque desktop above other desktop windows. Use `reef --window` for click feeding if that happens. Press Escape to close the window.

The commands below assume `$HOME/.local/bin` is on your PATH. While Reef runs, open the live shop with `reef --shop`. In window mode press S for the shop, click a fish to inspect it, or click open water to feed. Outside feeding mode the X11 desktop remains click-through. Use `reef --food 1` for flakes, `reef --food 2` for pellets or `reef --food 3` for brine shrimp. Use `reef --buy 1` through `reef --buy 8` in the order shown above. Number 6 buys a grouper, 7 a reef shark and 8 an octopus. Omit the number to list choices. Use `reef --status` to check the latest saved balance, residents and eggs. If you cannot afford a purchase, your balance stays unchanged.

Wayland sessions default to a regular window through XWayland. Native Wayland wallpaper protocols are not implemented. Data lives in `$XDG_DATA_HOME/reef/growth` or `~/.local/share/reef/growth`.

## Life on the reef

Fish roam between the sand and surface and sometimes swim beyond either side of the display. They turn out of sight and come back through the same edge. Food interrupts these trips. Hunting takes place on screen. Clownfish and grammas dart and coast, tangs sustain longer strokes, and reef sharks cruise with a slower tail beat and turn in wider arcs. Fish bank and bend through turns. Tail cadence rises with effort. Tail motion travels down the spine, pectoral fins paddle, and the gill covers move as the fish breathe. Swimmers anticipate crossings and give neighbours in their depth layer room to pass. After a bite, a fish pauses briefly so others can feed.

Branching coral colonies have animated polyps. Sea grass and anemones bend with the current. These movements are visual effects. Fish growth and eggs persist between sessions.

## Aquarium window

Click **🐠** in the macOS menu bar for the feeding menu and direct links to each aquarium tab, or run `reef --shop` while Reef is running on Linux.

- **Fish shop** shows a live preview, prices, your balance and the population.
- **My fish** shows individual profiles. Select a fish and confirm its sale to remove it permanently. Resale starts at 50% of the purchase price and gains one percentage point per bite up to 75%, rounded down to whole coins. Eggs stay in the nursery.
- **Food** selects the food used for desktop feeding. Choose **Feed tank** to drop a serving immediately.
- **Nursery** shows each egg's remaining time, fry and breeding readiness by species, and the number of births and deaths.

## Feeding and care

Choose **🐠 → Food** on macOS or use the **Food** tab in the aquarium window. A checkmark in the menu shows the current food. Flakes drift, pellets sink faster, and brine shrimp dart in the current. Fish track individual morsels, anticipate their fall and draw them into their mouths before swallowing. A full fish ignores food until its fullness falls below 94%. There is no fixed population limit for purchases or hatching. On Linux, use Prev and Next to browse longer lists. The shop starts you with 40 coins. Each bite earns one coin, or two for a preferred food.

### Size references

The desktop scene represents 6.4 metres of water vertically. The fish use a common scale based on maximum total lengths, so a fully grown clownfish is about 1.7% of screen height from nose to tail. Turning, tail beats and curled arms change the visible span. Growth with meals is a game rule. **My fish** shows simulated length and the shop enlarges previews to reveal markings.

| Shop fish | Coins | Preferred food | Reference species and length |
| --- | ---: | --- | --- |
| Clownfish | 12 | Flakes | [Ocellaris clownfish, 11 cm](https://www.fishbase.org/summary/6509) |
| Blue tang | 16 | Pellets | [Palette surgeonfish, 31 cm](https://www.fishbase.se/FieldGuide/FieldGuideSummary.php?c_code=036&genusname=Paracanthurus&speciesname=hepatus) |
| Butterflyfish | 18 | Brine shrimp | [Vagabond butterflyfish, 23 cm](https://www.fishbase.se/Fieldguide/FieldGuideSummary.php?c_code=258&genusname=Chaetodon&speciesname=vagabundus) |
| Royal gramma | 24 | Flakes | [Fairy basslet, 7.5 cm](https://sta.uwi.edu/fst/lifesciences/sites/default/files/lifesciences/documents/ogatt/Gramma_loreto%20-%20Fairy%20Basslet.pdf) |
| Copperband | 28 | Pellets | [Copperband butterflyfish, 20 cm](https://www.fishbase.se/Fieldguide/FieldGuideSummary.php?c_code=036&genusname=Chelmon&speciesname=rostratus) |
| Grouper | 36 | Brine shrimp | [Coral hind, 50 cm](https://fishbase.se/Fieldguide/FieldGuideSummary.php?c_code=360&genusname=Cephalopholis&speciesname=miniata) |
| Reef shark | 160 | Brine shrimp | [Blacktip reef shark, 200 cm](https://www.fishbase.se/FieldGuide/FieldGuideSummary.php?c_code=036&genusname=Carcharhinus&speciesname=melanopterus) |
| Octopus | 120 | Brine shrimp | [Day octopus, 80 cm](https://tongafish.gov.to/images/Fisheries/National-Coastal-Fisheries-Management-and-Development-Plan-2023---2026.pdf#page=42) |

For the octopus, the extended head-to-arm-tip measurement approximates its animated spread. Predator diets and population dynamics are gameplay choices.

### Visiting predators

A fed reef can grow past 36 residents. If you go 30 active minutes without dropping food, pairs stop laying eggs once residents plus eggs reach 36. Eggs already laid always hatch. Above 36 living residents, a wild spotted grouper or striped shark can visit at most once every five minutes. The fish icon warns you five minutes before the first visit.

Visitors enter from the side, pursue prey for up to 45 seconds and leave after one catch. Dropping a serving sends a visitor away and restarts the 30-minute timer. Visitors cannot be bought or sold. They leave resident sharks and octopuses alone. Fish can escape, so the population can stay above 36. Larger populations require more computing power.

**Resident predators** — Purchased and hatched predators still hunt according to their own hunger at any population. Purchased predators start at 68% fullness. After about 22 active minutes without food, a new predator reaches 50% hunger and starts hunting. Groupers hunt fish smaller than 74% of their length. Sharks and octopuses prefer groupers. At 65% hunger they can hunt smaller nonpredatory fish if no groupers remain. Predators already at 50% hunger or higher when Reef opens give you five active minutes to feed them before hunting. Octopuses crawl along the seabed and shelter among coral. When hungry they stalk prey from below. They also collect food that sinks to the bottom. Fry cannot hunt. A targeted fish bursts toward coral, avoiding routes past the predator. The burst fades in open water. Reaching the branches breaks pursuit and shelters the fish for 6–12 seconds while the hunter moves away. A grouper fleeing a shark or octopus stops hunting. Check **My fish** to see who is fleeing or hiding. Feeding interrupts the hunt and reserves food for hungry predators. A successful hunt permanently removes the prey.

Check **My fish** for health and hunger, and **Nursery** for egg timers. After five bites, nearby fish of the same species can breed if both are at least 65% full and above 80% health. Each pair produces one egg, which hatches after two active minutes. Each parent waits two active hours before breeding again. Fry grow as they eat.

A full stomach drops to 75% in three minutes, then empties over 90 active minutes for non-fry predators or six active hours for other fish. The 🐠 icon shows an exclamation mark at 45% hunger for non-fry predators or above 85% hunger for any fish. At zero fullness health falls, taking 24 active hours to reach zero from full health. Eating restores health over time. Old age arrives after 600 active hours. If the last resident dies or is sold and there are no eggs, a balance below 12 coins is topped up to 12 for a clownfish. If eggs remain, wait for a hatchling and feed it to earn coins. Closing the app or pausing freezes the simulation. These timings and diet preferences are game rules.

## Background performance

Select **🐠 → Eco mode** on macOS, or start with `reef --eco` on either platform, to cap normal rendering at 20 FPS. Click-anywhere feeding keeps its 30 FPS target. The Mac menu remembers your preference. Changing the frame rate leaves simulation time unchanged.

Reef stops drawing the aquarium while it is covered. Hunger, predation, growth and hatching still run. Pause or quit to freeze the simulation.

On macOS, Reef combines window visibility notifications with the union of normal window bounds over the usable desktop. The Dock and menu bar are excluded. Below 0.5% exposed, drawing stops. At 0.5–15% it targets 8 FPS, at 15–40% it targets 15 FPS and otherwise it targets 30 FPS. Coverage is checked about twice per second. A transparent window reporting opaque bounds can affect this estimate. Run with `--trace` to log frame-rate transitions.

On Linux the app follows X11 visibility and map events, which may vary by compositor. A visible aquarium window can keep its own preview active while the wallpaper is covered.

## Saves and privacy

Reef stores progress locally. It has no accounts, analytics or network service. On macOS, desktop interaction checks mouse clicks, the active app and window bounds. It does not record screen images. The optional snapshot command renders an isolated test tank.

Quit Reef before copying or restoring the `growth` file. Keep a backup before upgrading. If Reef reports an invalid save, preserve the original file and restore a known good copy. Moving the file aside starts a new reef on next launch.

## Development

```sh
make
make test
./reef --version
./reef --help
```

The Cocoa and X11 hosts share the C++17 simulation and GLSL renderer. OpenGL is deprecated on macOS. Reef uses the macOS 3.2 core profile. All models and textures are generated in code.

On macOS, run `./reef --showcase --snapshot frame.ppm` to exercise the shop, feeding controls and renderer without changing saved progress. On Linux, run `./reef --smoke` with an X display. For headless Linux tests use `xvfb-run -a ./reef --smoke`.

See [Contributing](CONTRIBUTING.md) for testing and issue reporting.

## License

[MIT](LICENSE) © 2026 Reef contributors.

## Orcas and readable fish sizes (0.14.0)

Orcas are the alpha predators of the reef. They hunt reef sharks, taking separate, nonfatal bites with a four-second recovery between strikes. Sharks flee through open water. Other predators cannot eat orcas, and orcas leave the smaller reef residents alone. Keep orcas fed to deter shark hunting. They cost 320 coins in the shop.

On macOS, launch with `--add-orcas` to adopt a pair for an existing reef. This is a one-time convenience: if an orca already lives in your reef, it adds none. Existing residents and coins are preserved. Orca bites leave sharks alive. Other causes of death, including starvation and old age, still apply.

Small fish now have a minimum display size that grows with meals. Fry are smaller; biological lengths used for diets remain unchanged. Orcas and sharks retain their much larger silhouettes.

### Orca appearance (0.14.1)

Orcas now use a dedicated model with a blunt head, rounded paddle flippers, small dark eyes, clean white eye patches and a belly blaze. Their tail strokes move vertically. Their display scale is reduced by 35% from the initial orca release so the pair fits the aquarium; biological lengths and shark-hunting rules are unchanged.

### Visible shark bites (0.14.2)

![Head, flank and tail bite marks on surviving sharks in an isolated test scene](bites.png)

Orcas aim at the head, flank or tail. A bite removes 18, 12 or 7 health points respectively. Damage follows the actual mouth contact position; a strike carves a visible notch and leaves a dark wound rim on that part of the shark. The marks move with the shark and also appear in its shop portrait. Marks are saved locally and remain as scars when health recovers.

Sharks survive bites with at least 12% health, and orcas leave sharks at 22% health or below alone. Each successful bite feeds the orca, followed by a recovery interval. Feeding an injured shark restores health through the normal simulation. Existing REEF3 saves load without modification; new saves append an optional BITES1 section for the wound locations.

### Fish care alerts on macOS (0.14.3)

The menu-bar fish gains an amber warning badge when a resident needs feeding or has under 65% health. The badge pulses red when any resident has 30% health or less, or is nearly out of food (1% fullness or less). It stays visible while the aquarium is covered by other windows.

Hover over the icon for the number of fish at risk and the most urgent resident's health and hunger. Click the care warning in the menu to inspect that fish. The red pulse becomes steady when Reduce Motion is enabled, and warnings clear automatically as residents recover. Pausing the aquarium preserves the warning while freezing the simulation.

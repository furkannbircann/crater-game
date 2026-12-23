// PROTOTYPE - NOT FOR PRODUCTION
// Question: Elle kazmaktan uzay makinelerine geçiş, saatler boyunca "bir yükseltme daha" dedirtiyor mu?
// Date: 2026-12-23
// Every tuning value lives here, each with value, min, max and step. The game reads them live
// through tune.<name> (index.html); the tweak panel, an add-on, writes them back here.
window.CONFIG = {
  seed: 1, // every gameplay random call reads rng(), seeded from this (or ?seed= in the address)
  volume: { value: 0.5, min: 0, max: 1, step: 0.05 },
  look_speed: { value: 0.0022, min: 0.0005, max: 0.006, step: 0.0001 }, // radians per mouse pixel
  save_every: { value: 20, min: 5, max: 120, step: 5 }, // s between automatic saves

  // Player movement
  walk: { value: 5.2, min: 2, max: 10, step: 0.1 },            // m/s
  run_mult: { value: 1.55, min: 1, max: 2.5, step: 0.05 },     // Shift
  jump: { value: 5.4, min: 2, max: 10, step: 0.1 },            // m/s
  body_radius: { value: 0.3, min: 0.2, max: 0.4, step: 0.02 }, // m
  eye_gap: { value: 0.22, min: 0.1, max: 0.3, step: 0.02 },   // open air the camera keeps around itself, m
  step_up: { value: 0.8, min: 0, max: 1.2, step: 0.05 },       // tallest ledge walked over without a jump, m
  gravity: { value: 14, min: 5, max: 30, step: 0.5 },          // m/s2
  jet_speed: { value: 3.8, min: 1, max: 12, step: 0.1 },       // climb speed at level 1, m/s
  jet_speed_step: { value: 1.0, min: 0, max: 4, step: 0.1 },   // more per level

  // Digging
  reach: { value: 4.4, min: 2, max: 8, step: 0.1 },            // m
  tool_radius: { value: 0.72, min: 0.4, max: 2, step: 0.02 },  // bite radius at level 1, m
  tool_radius_step: { value: 0.05, min: 0, max: 0.4, step: 0.01 }, // more per level
  shovel_time: { value: 0.46, min: 0.1, max: 1, step: 0.02 },  // s per bite, levels 1-2
  drill_time: { value: 0.26, min: 0.05, max: 0.5, step: 0.01 }, // s per bite, levels 3+ (beams too)
  hard_clay: { value: 0.92, min: 0.4, max: 1, step: 0.02 },    // bite size kept in each layer
  hard_rock: { value: 0.8, min: 0.4, max: 1, step: 0.02 },
  hard_basalt: { value: 0.72, min: 0.4, max: 1, step: 0.02 },
  hard_iron: { value: 0.66, min: 0.4, max: 1, step: 0.02 },
  hard_void: { value: 0.6, min: 0.4, max: 1, step: 0.02 },
  tidy_wear: { value: 0.6, min: 0, max: 1, step: 0.05 },       // how much of each bump a bite wears off
  tidy_piece: { value: 500, min: 0, max: 2000, step: 50 },     // a loose piece up to this many voxels falls whole

  // Layers: depth where each starts, m (a restart applies them)
  depth_clay: { value: 6, min: 3, max: 10, step: 0.5 },
  depth_rock: { value: 14, min: 11, max: 20, step: 0.5 },
  depth_basalt: { value: 24, min: 21, max: 30, step: 0.5 },
  depth_iron: { value: 36, min: 33, max: 42, step: 0.5 },
  depth_void: { value: 48, min: 45, max: 54, step: 0.5 },

  // What the ground is worth
  kg_per_m3: { value: 6, min: 1, max: 20, step: 0.5 },
  val_dust: { value: 0.25, min: 0.05, max: 2, step: 0.05 },    // money per kg
  val_clay: { value: 0.45, min: 0.05, max: 4, step: 0.05 },
  val_rock: { value: 1.2, min: 0.1, max: 8, step: 0.1 },
  val_basalt: { value: 2.6, min: 0.2, max: 20, step: 0.1 },
  val_iron: { value: 5.4, min: 0.5, max: 40, step: 0.1 },
  val_void: { value: 11, min: 1, max: 80, step: 0.5 },
  val_turquoise: { value: 14, min: 2, max: 100, step: 1 },     // money per crystal
  val_gold: { value: 45, min: 5, max: 400, step: 5 },
  val_star: { value: 150, min: 20, max: 2000, step: 10 },
  val_iridium: { value: 420, min: 50, max: 4000, step: 10 },
  val_nebula: { value: 1200, min: 100, max: 10000, step: 50 },
  depth_bonus: { value: 0.04, min: 0, max: 0.2, step: 0.005 }, // more value per metre down
  ore_density: { value: 0.045, min: 0.01, max: 0.12, step: 0.005 }, // crystals per m3 (a restart applies it)

  // Bag, fuel
  bag_cap: { value: 100, min: 30, max: 400, step: 10 },        // kg at level 1
  bag_step: { value: 1.5, min: 1.1, max: 3, step: 0.05 },     // times per level
  fuel_cap: { value: 100, min: 30, max: 400, step: 10 },
  fuel_step: { value: 1.35, min: 1.1, max: 3, step: 0.05 },
  fuel_use: { value: 0.5, min: 0, max: 3, step: 0.05 },        // per s just under the surface
  fuel_depth: { value: 0.08, min: 0, max: 0.4, step: 0.01 },   // share more per metre down
  fuel_jet: { value: 5, min: 0, max: 20, step: 0.5 },          // per s of jetpack
  fuel_core: { value: 1.4, min: 1, max: 3, step: 0.1 },        // times while carrying the core
  fuel_lost: { value: 0.5, min: 0, max: 1, step: 0.05 },       // share of the bag lost on empty

  // Upgrade prices: first price, and times per level bought
  tool_cost: { value: 220, min: 10, max: 500, step: 5 },
  tool_growth: { value: 4.6, min: 1.5, max: 8, step: 0.1 },
  bag_cost: { value: 220, min: 5, max: 500, step: 5 },
  bag_growth: { value: 2.7, min: 1.2, max: 6, step: 0.1 },
  fuel_cost: { value: 180, min: 5, max: 500, step: 5 },
  fuel_growth: { value: 3, min: 1.2, max: 6, step: 0.1 },
  jet_cost: { value: 280, min: 5, max: 500, step: 5 },
  jet_growth: { value: 3.3, min: 1.2, max: 6, step: 0.1 },
  hoist_cost: { value: 500, min: 5, max: 1000, step: 5 },
  hoist_growth: { value: 2.9, min: 1.2, max: 6, step: 0.1 },
  drill_cost: { value: 1200, min: 5, max: 2000, step: 10 },
  drill_growth: { value: 3.1, min: 1.2, max: 6, step: 0.1 },
  scoop_cost: { value: 240, min: 5, max: 1000, step: 5 },
  scoop_growth: { value: 2.6, min: 1.2, max: 6, step: 0.1 },
  belt_cost: { value: 550, min: 5, max: 1000, step: 5 },
  belt_growth: { value: 2.9, min: 1.2, max: 6, step: 0.1 },
  furnace_cost: { value: 900, min: 5, max: 1000, step: 5 },
  furnace_growth: { value: 2.5, min: 1.2, max: 6, step: 0.1 },
  mate_cost: { value: 350, min: 5, max: 1000, step: 5 },
  mate_growth: { value: 3.2, min: 1.2, max: 6, step: 0.1 },
  furnace_bonus: { value: 0.2, min: 0, max: 1, step: 0.05 },   // more sale price per level
  scan_cost: { value: 320, min: 5, max: 600, step: 5 },
  scan_growth: { value: 3.5, min: 1, max: 10, step: 0.05 },
  drone_cost: { value: 40000, min: 5, max: 45000, step: 5 },
  drone_growth: { value: 2.4, min: 1, max: 10, step: 0.05 },
  dish_cost: { value: 250000, min: 5, max: 300000, step: 5 },
  dish_growth: { value: 1.8, min: 1, max: 10, step: 0.05 },
  laser_cost: { value: 1200000, min: 5, max: 2000000, step: 5 },
  laser_growth: { value: 1.7, min: 1, max: 10, step: 0.05 },

  // Building prices: first one, and times per one standing
  build_hoist: { value: 30, min: 5, max: 500, step: 5 },
  build_hoist_growth: { value: 5, min: 1, max: 10, step: 0.5 },
  build_drill: { value: 800, min: 10, max: 2000, step: 10 },
  build_drill_growth: { value: 2.8, min: 1, max: 6, step: 0.1 },
  build_scoop: { value: 180, min: 10, max: 1000, step: 10 },
  build_scoop_growth: { value: 2.4, min: 1, max: 6, step: 0.1 },
  build_belt: { value: 200, min: 10, max: 2000, step: 10 },    // one hoist's belt, whatever its length
  build_belt_growth: { value: 2, min: 1, max: 5, step: 0.1 },
  build_drone: { value: 35000, min: 5, max: 140000, step: 5 },
  build_drone_growth: { value: 5, min: 1, max: 10, step: 0.05 },
  build_gate: { value: 25000, min: 5, max: 45000, step: 5 },
  build_dish: { value: 250000, min: 5, max: 1000000, step: 5 },
  build_dish_growth: { value: 2.4, min: 1, max: 10, step: 0.05 },
  build_laser: { value: 1300000, min: 5, max: 1500000, step: 5 },
  build_laser_growth: { value: 1.9, min: 1, max: 10, step: 0.05 },

  // Bucket hoist
  lift_cap: { value: 80, min: 20, max: 500, step: 10 },        // kg a trip at level 1
  lift_step: { value: 1.7, min: 1.1, max: 3, step: 0.05 },
  lift_speed: { value: 5, min: 1, max: 20, step: 0.5 },        // m/s at level 1
  lift_speed_step: { value: 1.2, min: 1, max: 2, step: 0.05 },
  lift_catch: { value: 6, min: 2, max: 12, step: 0.5 },        // m around the bucket it collects from
  lift_catch_step: { value: 0.6, min: 0, max: 2, step: 0.1 },
  lift_boom: { value: 11, min: 4, max: 16, step: 0.5 },         // boom length, m (new hoists)

  // Turning scoop: the first digging machine, a wide pit, dust and clay only
  scoop_time: { value: 3, min: 0.2, max: 10, step: 0.1 },      // s per bite at level 1
  scoop_time_step: { value: 0.86, min: 0.4, max: 1, step: 0.02 },
  scoop_radius: { value: 0.5, min: 0.3, max: 1.2, step: 0.02 }, // m
  scoop_radius_step: { value: 0.04, min: 0, max: 0.3, step: 0.01 },
  scoop_width: { value: 3.2, min: 2, max: 4.5, step: 0.1 },    // radius of the pit it clears, m
  scoop_cap: { value: 60, min: 10, max: 500, step: 5 },        // kg it holds at level 1
  scoop_cap_step: { value: 1.6, min: 1, max: 3, step: 0.1 },

  // Automatic drill
  auto_time: { value: 2.6, min: 0.1, max: 10, step: 0.05 },     // s per bite at level 1
  auto_time_step: { value: 0.9, min: 0.4, max: 1, step: 0.02 },
  auto_radius: { value: 0.5, min: 0.3, max: 1.5, step: 0.05 },
  auto_radius_step: { value: 0.05, min: 0, max: 0.5, step: 0.01 },
  auto_width: { value: 1.9, min: 1, max: 4, step: 0.1 },       // radius of the shaft it sinks, m
  auto_cap: { value: 120, min: 20, max: 1000, step: 10 },      // kg it holds at level 1
  auto_cap_step: { value: 1.7, min: 1, max: 3, step: 0.1 },

  // Belt
  belt_speed: { value: 1.6, min: 0.5, max: 8, step: 0.1 },     // m/s at level 1
  belt_speed_step: { value: 1.15, min: 1, max: 2, step: 0.05 },
  belt_lump: { value: 12, min: 2, max: 100, step: 1 },         // kg a lump at level 1
  belt_lump_step: { value: 1.7, min: 1, max: 3, step: 0.1 },

  // The scanner (Q)
  scan_range: { value: 9, min: 3, max: 40, step: 1 }, // m at level 1
  scan_range_step: { value: 3, min: 0, max: 10, step: 0.5 },
  scan_wait: { value: 25, min: 2, max: 90, step: 1 }, // s between scans at level 1
  scan_wait_step: { value: 0.85, min: 0.4, max: 1, step: 0.01 },
  scan_show: { value: 7, min: 1, max: 20, step: 0.5 }, // s the crystals shine

  // The machine seller: the fee that opens each lock, once
  open_hoist: { value: 20, min: 0, max: 500, step: 5 },
  open_scoop: { value: 60, min: 0, max: 1000, step: 5 },
  open_drill: { value: 600, min: 0, max: 5000, step: 50 },
  open_belt: { value: 150, min: 0, max: 2000, step: 10 },
  open_drone: { value: 30000, min: 0, max: 200000, step: 1000 },
  open_gate: { value: 15000, min: 0, max: 100000, step: 1000 },
  open_dish: { value: 200000, min: 0, max: 1000000, step: 10000 },
  open_laser: { value: 1000000, min: 0, max: 5000000, step: 50000 },

  // Lamps for the pit walls (belt slot 3), free
  lamp_max: { value: 24, min: 4, max: 60, step: 1 },           // how many you own (a reload applies it)
  lamp_light: { value: 2, min: 0.5, max: 20, step: 0.5 },
  lamp_range: { value: 12, min: 4, max: 24, step: 1 },         // m (a reload applies it)

  // Bent time: the deepest of the crew sets the speed of the machines; people always move at their own
  time_max: { value: 5, min: 1, max: 10, step: 0.5 },          // times faster with a diver at the core
  time_base: { value: 0.55, min: 0.2, max: 1.5, step: 0.05 },   // the machines' own pace, which the screen calls x1
  time_oper: { value: 0.5, min: 0, max: 1, step: 0.05 },       // share of the bend every other role makes
  diver_fuel: { value: 0.75, min: 0.3, max: 1, step: 0.05 },   // a diver's fuel use
  crack_every: { value: 60, min: 10, max: 300, step: 5 },      // s to the next cracked machine at x2, half that at x3
  crack_share: { value: 0.5, min: 0.1, max: 1, step: 0.05 },   // never more of the machines cracked at once
  fix_time: { value: 1.6, min: 0.5, max: 5, step: 0.1 },       // s to mend one
  fix_from: { value: 0.55, min: 0.1, max: 0.9, step: 0.05 },   // the bright part of the bar, where an operator tunes the machine
  fix_to: { value: 0.8, min: 0.2, max: 1, step: 0.05 },
  tune_time: { value: 25, min: 5, max: 120, step: 5 },         // s a tuned machine runs half as fast again
  // The crew: up to four, each with a role of its own
  crew_price: { value: 0.1, min: 0, max: 1, step: 0.05 },     // dearer per head from the third on
  geo_range: { value: 1.5, min: 1, max: 3, step: 0.1 },        // a geologist's scan reaches this much further
  geo_bonus: { value: 1.5, min: 1, max: 3, step: 0.1 },        // times the price of ore a geologist marked
  geo_show: { value: 20, min: 5, max: 90, step: 1 },           // s its marks last
  geo_every: { value: 30, min: 5, max: 120, step: 1 },         // s between a geologist bot's scans
  carry_cap: { value: 1.5, min: 1, max: 4, step: 0.1 },        // times the load a carrier takes
  can_share: { value: 0.5, min: 0.1, max: 1, step: 0.05 },     // of a full tank in the carrier's can
  help_at: { value: 0.45, min: 0.1, max: 0.9, step: 0.05 },    // a carrier comes when a tank falls below this
  mate_air: { value: 50, min: 10, max: 300, step: 5 },         // s the partner stays down as a diver at level 1
  mate_air_step: { value: 12, min: 0, max: 60, step: 1 },
  mate_rest: { value: 12, min: 2, max: 60, step: 1 },          // s it rests after a dive

  // The moon: it grows from what you sell, and is walked and dug once the core has woken it
  moon_full: { value: 600000, min: 50000, max: 2000000, step: 10000 }, // kg sold for a full moon
  moon_min: { value: 10, min: 8, max: 14, step: 0.5 },         // m, the smallest ball you can land on
  moon_max: { value: 15, min: 10, max: 16, step: 0.5 },        // m, the largest
  moon_gravity: { value: 0.34, min: 0.1, max: 1, step: 0.02 }, // share of the crater's pull
  moon_lighter: { value: 0.1, min: 0, max: 0.14, step: 0.01 }, // share of that lost with every vein lit
  moon_veins: { value: 6, min: 2, max: 7, step: 1 },
  moon_ore: { value: 0.012, min: 0, max: 0.05, step: 0.002 },  // crystals per m3
  moon_ring: { value: 1500, min: 100, max: 20000, step: 100 }, // kg sold later for each stone of its ring

  // The moon and the star: while they stand side by side their light falls into the crater, and mirrors carry it down
  sky_every: { value: 240, min: 30, max: 900, step: 10 },      // s the star is away between two meetings
  sky_hold: { value: 75, min: 15, max: 300, step: 5 },         // s they stay side by side
  light_reach: { value: 3.5, min: 1, max: 8, step: 0.5 },      // m from a beam that a machine still takes light
  light_hold: { value: 330, min: 30, max: 1200, step: 10 },    // s a lit machine cannot crack; longer than one round, so light at every meeting keeps it whole
  open_mirror: { value: 400000, min: 0, max: 5000000, step: 10000 },
  build_mirror: { value: 60000, min: 5, max: 1000000, step: 1000 },
  build_mirror_growth: { value: 1.35, min: 1, max: 5, step: 0.05 },

  // The star maze that seals the core (a reload applies these; a changed maze starts over)
  maze_size: { value: 10, min: 6, max: 13, step: 1 },           // cells a side
  maze_cell: { value: 3.2, min: 2.8, max: 4.5, step: 0.1 },    // m
  maze_height: { value: 3.4, min: 2.8, max: 6, step: 0.1 },    // m, taller than a jump
  maze_loops: { value: 6, min: 0, max: 30, step: 1 },         // walls taken out, so there is more than one way round
  maze_gates: { value: 28, min: 4, max: 40, step: 1 },         // light walls, turquoise and pink
  maze_switches: { value: 8, min: 2, max: 10, step: 1 },
  maze_presses: { value: 4, min: 1, max: 8, step: 1 },         // the fewest switch presses the way through must need
  maze_steps: { value: 46, min: 10, max: 90, step: 2 },        // and the fewest cells it must cross

  // The cheat screen (type hile while playing), for testing only
  cheat_cash: { value: 1000000, min: 1000, max: 100000000, step: 1000 }, // money one press gives
  cheat_speed: { value: 10, min: 2, max: 40, step: 1 },        // times faster the machines run
  cheat_dig_radius: { value: 2, min: 0.5, max: 3, step: 0.1 }, // m
  cheat_dig_time: { value: 0.12, min: 0.05, max: 0.5, step: 0.01 }, // s per bite

  // Drone nest
  drone_speed: { value: 6, min: 1, max: 30, step: 0.5 }, // m/s at level 1
  drone_speed_step: { value: 1.12, min: 1, max: 2, step: 0.01 },
  drone_cap: { value: 90, min: 10, max: 1000, step: 10 }, // kg a drone at level 1
  drone_cap_step: { value: 1.6, min: 1, max: 3, step: 0.05 },

  // Asteroid catcher
  dish_time: { value: 60, min: 5, max: 300, step: 5 }, // s an asteroid at level 1
  dish_time_step: { value: 0.95, min: 0.5, max: 1, step: 0.01 },
  dish_val: { value: 1300, min: 50, max: 50000, step: 50 }, // money an asteroid at level 1, before the furnace
  dish_val_step: { value: 1.5, min: 1, max: 4, step: 0.05 },

  // Orbital laser
  laser_time: { value: 2.6, min: 0.1, max: 3, step: 0.05 }, // s a bite at level 1
  laser_time_step: { value: 0.9, min: 0.4, max: 1, step: 0.02 },
  laser_radius: { value: 0.75, min: 0.3, max: 2, step: 0.05 },
  laser_radius_step: { value: 0.05, min: 0, max: 0.3, step: 0.01 },
  laser_width: { value: 3, min: 1, max: 6, step: 0.1 }, // radius of the shaft it burns, m

  // The bot partner
  mate_speed: { value: 3.4, min: 1, max: 10, step: 0.1 },      // m/s
  mate_speed_step: { value: 0.4, min: 0, max: 2, step: 0.1 },
  mate_cap: { value: 45, min: 10, max: 300, step: 5 },         // kg at level 1
  mate_cap_step: { value: 1.6, min: 1, max: 3, step: 0.1 },
  mate_time: { value: 0.75, min: 0.1, max: 2, step: 0.05 },    // s per bite
};

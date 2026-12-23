// PROTOTYPE - NOT FOR PRODUCTION
// Question: Elle kazmaktan makinelere geçiş, 20 dakika boyunca "bir yükseltme daha" dedirtiyor mu?
// Date: 2026-12-23
// Every tuning value lives here, each with value, min, max and step. The game reads them live
// through tune.<name> (index.html); the tweak panel, an add-on, writes them back here.
window.CONFIG = {
  seed: 1, // every gameplay random call reads rng(), seeded from this (or ?seed= in the address)
  volume: { value: 0.5, min: 0, max: 1, step: 0.05 },
  look_speed: { value: 0.0022, min: 0.0005, max: 0.006, step: 0.0001 }, // radians per mouse pixel

  // Player movement
  walk: { value: 5.2, min: 2, max: 10, step: 0.1 },            // m/s
  run_mult: { value: 1.55, min: 1, max: 2.5, step: 0.05 },     // Shift
  jump: { value: 5.4, min: 2, max: 10, step: 0.1 },            // m/s
  body_radius: { value: 0.3, min: 0.2, max: 0.4, step: 0.02 }, // m
  step_up: { value: 0.8, min: 0, max: 1.2, step: 0.05 },       // tallest ledge walked over without a jump, m
  gravity: { value: 14, min: 5, max: 30, step: 0.5 },          // m/s2
  jet_speed: { value: 3.8, min: 1, max: 12, step: 0.1 },       // climb speed at level 1, m/s
  jet_speed_step: { value: 1.1, min: 0, max: 4, step: 0.1 },   // more per level

  // Digging
  reach: { value: 4.4, min: 2, max: 8, step: 0.1 },            // m
  tool_radius: { value: 0.72, min: 0.4, max: 2, step: 0.02 },  // bite radius at level 1, m
  tool_radius_step: { value: 0.12, min: 0, max: 0.4, step: 0.01 }, // more per level
  shovel_time: { value: 0.46, min: 0.1, max: 1, step: 0.02 },  // s per bite, levels 1-2
  drill_time: { value: 0.2, min: 0.05, max: 0.5, step: 0.01 }, // s per bite, levels 3+
  hard_clay: { value: 0.92, min: 0.4, max: 1, step: 0.02 },    // bite size kept in each layer
  hard_rock: { value: 0.8, min: 0.4, max: 1, step: 0.02 },
  hard_basalt: { value: 0.72, min: 0.4, max: 1, step: 0.02 },
  tidy_wear: { value: 0.6, min: 0, max: 1, step: 0.05 },       // how much of each bump a bite wears off
  tidy_piece: { value: 500, min: 0, max: 2000, step: 50 },     // a loose piece up to this many voxels falls whole

  // Layers: depth where each starts, m (a restart applies them)
  depth_clay: { value: 6, min: 3, max: 10, step: 0.5 },
  depth_rock: { value: 14, min: 11, max: 20, step: 0.5 },
  depth_basalt: { value: 24, min: 21, max: 30, step: 0.5 },

  // What the ground is worth
  kg_per_m3: { value: 6, min: 1, max: 20, step: 0.5 },
  val_dust: { value: 0.25, min: 0.05, max: 2, step: 0.05 },    // money per kg
  val_clay: { value: 0.45, min: 0.05, max: 4, step: 0.05 },
  val_rock: { value: 1.1, min: 0.1, max: 8, step: 0.1 },
  val_basalt: { value: 2.6, min: 0.2, max: 20, step: 0.1 },
  val_turquoise: { value: 14, min: 2, max: 100, step: 1 },     // money per crystal
  val_gold: { value: 50, min: 5, max: 400, step: 5 },
  val_star: { value: 260, min: 20, max: 2000, step: 10 },
  depth_bonus: { value: 0.05, min: 0, max: 0.2, step: 0.005 }, // more value per metre down
  ore_density: { value: 0.06, min: 0.01, max: 0.12, step: 0.005 }, // crystals per m3 (a restart applies it)

  // Bag, fuel
  bag_cap: { value: 100, min: 30, max: 400, step: 10 },        // kg at level 1
  bag_step: { value: 1.65, min: 1.1, max: 3, step: 0.05 },     // times per level
  fuel_cap: { value: 100, min: 30, max: 400, step: 10 },
  fuel_step: { value: 1.4, min: 1.1, max: 3, step: 0.05 },
  fuel_use: { value: 0.5, min: 0, max: 3, step: 0.05 },        // per s just under the surface
  fuel_depth: { value: 0.08, min: 0, max: 0.4, step: 0.01 },   // share more per metre down
  fuel_jet: { value: 5, min: 0, max: 20, step: 0.5 },          // per s of jetpack
  fuel_core: { value: 1.4, min: 1, max: 3, step: 0.1 },        // times while carrying the core
  fuel_lost: { value: 0.5, min: 0, max: 1, step: 0.05 },       // share of the bag lost on empty

  // Upgrade prices: first price, and times per level bought
  tool_cost: { value: 60, min: 10, max: 500, step: 5 },
  tool_growth: { value: 4.3, min: 1.5, max: 8, step: 0.1 },
  bag_cost: { value: 40, min: 5, max: 500, step: 5 },
  bag_growth: { value: 2.4, min: 1.2, max: 6, step: 0.1 },
  fuel_cost: { value: 45, min: 5, max: 500, step: 5 },
  fuel_growth: { value: 2.6, min: 1.2, max: 6, step: 0.1 },
  jet_cost: { value: 70, min: 5, max: 500, step: 5 },
  jet_growth: { value: 2.8, min: 1.2, max: 6, step: 0.1 },
  hoist_cost: { value: 120, min: 5, max: 1000, step: 5 },
  hoist_growth: { value: 3.2, min: 1.2, max: 6, step: 0.1 },
  drill_cost: { value: 260, min: 5, max: 2000, step: 10 },
  drill_growth: { value: 3.5, min: 1.2, max: 6, step: 0.1 },
  belt_cost: { value: 110, min: 5, max: 1000, step: 5 },
  belt_growth: { value: 3, min: 1.2, max: 6, step: 0.1 },
  furnace_cost: { value: 130, min: 5, max: 1000, step: 5 },
  furnace_growth: { value: 3.2, min: 1.2, max: 6, step: 0.1 },
  mate_cost: { value: 90, min: 5, max: 1000, step: 5 },
  mate_growth: { value: 2.8, min: 1.2, max: 6, step: 0.1 },
  furnace_bonus: { value: 0.2, min: 0, max: 1, step: 0.05 },   // more sale price per level

  // Building prices: first one, and times per one standing
  build_hoist: { value: 40, min: 5, max: 500, step: 5 },
  build_hoist_growth: { value: 5, min: 1, max: 10, step: 0.5 },
  build_drill: { value: 160, min: 10, max: 2000, step: 10 },
  build_drill_growth: { value: 2.6, min: 1, max: 6, step: 0.1 },
  build_belt: { value: 9, min: 1, max: 100, step: 1 },         // per metre
  build_belt_growth: { value: 2, min: 1, max: 5, step: 0.1 },

  // Bucket hoist
  lift_cap: { value: 80, min: 20, max: 500, step: 10 },        // kg a trip at level 1
  lift_step: { value: 1.9, min: 1.1, max: 3, step: 0.05 },
  lift_speed: { value: 5, min: 1, max: 20, step: 0.5 },        // m/s at level 1
  lift_speed_step: { value: 1.3, min: 1, max: 2, step: 0.05 },
  lift_catch: { value: 5.5, min: 2, max: 12, step: 0.5 },        // m around the bucket it collects from
  lift_catch_step: { value: 0.6, min: 0, max: 2, step: 0.1 },
  lift_boom: { value: 8, min: 4, max: 12, step: 0.5 },         // boom length, m (new hoists)

  // Automatic drill
  auto_time: { value: 0.6, min: 0.1, max: 2, step: 0.05 },     // s per bite at level 1
  auto_time_step: { value: 0.78, min: 0.4, max: 1, step: 0.02 },
  auto_radius: { value: 0.55, min: 0.3, max: 1.5, step: 0.05 },
  auto_radius_step: { value: 0.15, min: 0, max: 0.5, step: 0.01 },
  auto_width: { value: 1.9, min: 1, max: 4, step: 0.1 },       // radius of the shaft it sinks, m
  auto_cap: { value: 120, min: 20, max: 1000, step: 10 },      // kg it holds at level 1
  auto_cap_step: { value: 2, min: 1, max: 3, step: 0.1 },

  // Belt
  belt_speed: { value: 1.6, min: 0.5, max: 8, step: 0.1 },     // m/s at level 1
  belt_speed_step: { value: 1.25, min: 1, max: 2, step: 0.05 },
  belt_lump: { value: 12, min: 2, max: 100, step: 1 },         // kg a lump at level 1
  belt_lump_step: { value: 1.9, min: 1, max: 3, step: 0.1 },

  // The bot partner
  mate_speed: { value: 3.4, min: 1, max: 10, step: 0.1 },      // m/s
  mate_speed_step: { value: 0.6, min: 0, max: 2, step: 0.1 },
  mate_cap: { value: 45, min: 10, max: 300, step: 5 },         // kg at level 1
  mate_cap_step: { value: 1.8, min: 1, max: 3, step: 0.1 },
  mate_time: { value: 0.75, min: 0.1, max: 2, step: 0.05 },    // s per bite
};

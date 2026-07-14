#include "splashkit.h"

const int WINDOW_WIDTH  = 1100;
const int WINDOW_HEIGHT = 720;
 
// ── The diver can be alive (swimming) or dead ─────────────────────────────────
enum DiverState
{
    SWIMMING,
    DEAD
};
 
// ── The kinds of creature in the sea ──────────────────────────────────────────
enum CreatureType
{
    FISH,       // harmless
    JELLYFISH,  // stings: drains health
    OCTOPUS,    // instant death
    SHARK       // instant death
};
 
// ── The kinds of item the diver can collect ───────────────────────────────────
enum CollectibleType
{
    COIN,           // worth points
    TREASURE,       // worth more points
    OXYGEN_BUBBLE   // refills oxygen
};
 
// ── Array capacities (the most of each thing the game can hold at once) ───────
const int MAX_CREATURES    = 32;
const int MAX_COLLECTIBLES = 32;
const int MAX_POPUPS       = 16;
 
// ─────────────────────────────────────────────────────────────────────────────
//  Everything we track about the diver the player controls.
// ─────────────────────────────────────────────────────────────────────────────
struct Diver
{
    float x;             // position on screen (top-left of the diver bitmap)
    float y;
    int   health;        // 0..100; reaching 0 ends the game
    float oxygen_level;  // 0..100; reaching 0 ends the game
    int   score;
    float speed;         // pixels moved per key press frame
    int   state;         // SWIMMING or DEAD
    float hit_cooldown;  // seconds of invulnerability after a jellyfish sting
};
 
// ─────────────────────────────────────────────────────────────────────────────
//  A single sea creature. The "active / entered / wake_depth" fields control
//  the rule that dangerous creatures only appear once the diver dives to their
//  depth, swimming in from a screen edge rather than ambushing the diver.
// ─────────────────────────────────────────────────────────────────────────────
struct Creature
{
    float  x;               // position on screen (top-left of the bitmap)
    float  y;
    int    type;            // one of CreatureType
    int    move_direction;  // +1 = moving right, -1 = moving left
    float  speed;           // pixels per second
    float  scale;           // how much the bitmap is shrunk when drawn
    bool   dangerous;       // true for jellyfish, octopus and shark
    string bitmap_name;     // which loaded bitmap to draw
    bool   active;          // currently in play? (dangerous ones start dormant)
    int    home_zone;       // the ocean zone this creature belongs to
    bool   entered;         // has it finished swimming in from the edge?
    float  wake_depth;      // the diver's y must reach this for it to wake up
};
 
// ─────────────────────────────────────────────────────────────────────────────
//  A collectible item floating in the water.
// ─────────────────────────────────────────────────────────────────────────────
struct Collectible
{
    float x;             // position on screen (top-left of the bitmap)
    float y;
    int   type;          // one of CollectibleType
    int   point_value;   // points added when collected (0 for oxygen bubbles)
    bool  is_collected;  // hidden once collected, until it respawns
};
 
// ─────────────────────────────────────────────────────────────────────────────
//  One depth band of the ocean. The diver moves between three of these.
// ─────────────────────────────────────────────────────────────────────────────
struct Zone
{
    int   depth_start;        // top y of the band
    int   depth_end;          // bottom y of the band
    color background_color;   // darker the deeper you go
    float oxygen_drain_rate;  // oxygen lost per second in this band
};
 
// ─────────────────────────────────────────────────────────────────────────────
//  A short-lived "+10" / "+O2" label that floats up where an item was grabbed.
// ─────────────────────────────────────────────────────────────────────────────
struct Popup
{
    float  x;
    float  y;
    string text;       // e.g. "+10" or "+O2"
    float  lifetime;   // seconds left before it disappears
};
 
// ─────────────────────────────────────────────────────────────────────────────
//  All of the game's data in one place, so it is easy to pass around and reset.
// ─────────────────────────────────────────────────────────────────────────────
struct GameState
{
    Diver diver;
 
    Zone zones[3];
    int  current_zone;        // index into zones[] for where the diver is now
 
    Creature creatures[MAX_CREATURES];
    int      creature_count;
 
    Collectible collectibles[MAX_COLLECTIBLES];
    int         collectible_count;
 
    Popup popups[MAX_POPUPS];
    int   popup_count;
 
    int  high_score;
    bool game_over_screen;    // true once the diver dies, showing the end screen
};
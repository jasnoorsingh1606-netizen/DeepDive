#include "splashkit.h"
#include "games.h"
 

 
// ── How much each bitmap is shrunk when drawn (1.0 would be full size) ────────
const float DIVER_SCALE    = 0.40f;
const float FISH_SCALE     = 0.55f;
const float JELLY_SCALE    = 0.22f;
const float OCTOPUS_SCALE  = 0.55f;
const float SHARK_SCALE    = 0.40f;
const float COIN_SCALE     = 0.18f;
const float BUBBLE_SCALE   = 0.22f;

const float PICKUP_BONUS = 1.00f;
 
// For each sprite: ox/oy = where the drawing starts inside the image,
// fx/fy = how wide/tall the drawing is (all as fractions of the image).
// Measured by hand for each one. Jellyfish only uses its dome, and the
// round coin/bubble boxes are kept a bit smaller so they sit inside the circle
static void sprite_hitbox(const string &bmp, float &ox, float &oy, float &fx, float &fy)
{
    if (bmp == "diver")          { ox = 0.16f; oy = 0.29f; fx = 0.72f; fy = 0.40f; }
    else if (bmp == "fish")       { ox = 0.24f; oy = 0.35f; fx = 0.52f; fy = 0.40f; }
    else if (bmp == "shark")      { ox = 0.04f; oy = 0.10f; fx = 0.92f; fy = 0.82f; }
    else if (bmp == "jellyfish")  { ox = 0.27f; oy = 0.12f; fx = 0.46f; fy = 0.52f; } // dome only
    else if (bmp == "octopus")    { ox = 0.22f; oy = 0.24f; fx = 0.46f; fy = 0.40f; }
    else if (bmp == "coin")       { ox = 0.22f; oy = 0.22f; fx = 0.56f; fy = 0.56f; } // inside disc
    else if (bmp == "bubble")     { ox = 0.16f; oy = 0.15f; fx = 0.68f; fy = 0.68f; } // inside disc
    else                          { ox = 0.0f;  oy = 0.0f;  fx = 1.0f;  fy = 1.0f;  }
}
 
// Width/height of a bitmap after the given scale is applied.
static float scaled_width(const string &bmp_name, float scale)
{
    return bitmap_width(bitmap_named(bmp_name)) * scale;
}
 
static float scaled_height(const string &bmp_name, float scale)
{
    return bitmap_height(bitmap_named(bmp_name)) * scale;
}
 
// Works out a sprite's hitbox rectangle on screen.
// out_x/out_y is the top-left, out_w/out_h is the size.
// extra is kept as a margin makes the box bigger (>1) or smaller (<1).
static void hitbox_rect(const string &bmp, float x, float y, float scale, float extra,
                        float &out_x, float &out_y, float &out_w, float &out_h)
{
    float ox, oy, fx, fy;
    sprite_hitbox(bmp, ox, oy, fx, fy);
 
    float native_w = bitmap_width(bitmap_named(bmp));
    float native_h = bitmap_height(bitmap_named(bmp));
 
    float full_w = native_w * scale;   // image size after scaling
    float full_h = native_h * scale;
 
    // Scaling a bitmap around its CENTRE, not its top-left corner. So a
    // bitmap drawn at (x, y) keeps its centre where the unscaled centre would be,
    // and the scaled artwork's top-left actually appears at
    // x + native_w * (1 - scale) / 2 (and similarly for y). We add that shift so
    // the hitbox lines up with where the sprite is really drawn.
    float shift_x = native_w * (1.0f - scale) / 2.0f;
    float shift_y = native_h * (1.0f - scale) / 2.0f;
 
    float w = full_w * fx;
    float h = full_h * fy;
    float left = x + shift_x + full_w * ox;
    float top  = y + shift_y + full_h * oy;
 
    // Grow or shrink the box around its centre by the `extra` factor.
    float center_x = left + w / 2.0f;
    float center_y = top  + h / 2.0f;
    w *= extra;
    h *= extra;
    out_x = center_x - w / 2.0f;
    out_y = center_y - h / 2.0f;
    out_w = w;
    out_h = h;
}
 // Checks if two sprites overlap. Builds both hitboxes then sees if the
// rectangles intersect (overlap on both x and y).
static bool sprites_collide(
    const string &bmp_a, float ax, float ay, float scale_a, float extra_a,
    const string &bmp_b, float bx, float by, float scale_b, float extra_b)
{
    float a_x, a_y, a_w, a_h;
    float b_x, b_y, b_w, b_h;
    hitbox_rect(bmp_a, ax, ay, scale_a, extra_a, a_x, a_y, a_w, a_h);
    hitbox_rect(bmp_b, bx, by, scale_b, extra_b, b_x, b_y, b_w, b_h);
 
    return a_x < b_x + b_w &&   // A's left  is left of B's right
           a_x + a_w > b_x &&   // A's right is right of B's left
           a_y < b_y + b_h &&   // A's top   is above B's bottom
           a_y + a_h > b_y;     // A's bottom is below B's top
}
 

// Which bitmap represents a given collectible type.
static string collectible_bitmap(int type)
{
    if (type == COIN)     return "coin";
    return "bubble";
}
 
// How much the bitmap for a given collectible type is shrunk when drawn.
static float collectible_scale(int type)
{
    if (type == COIN)     return COIN_SCALE;
    return BUBBLE_SCALE;
}
 
// ─────────────────────────────────────────────────────────────────────────────
//  Move a collectible to a random spot in the playable area, leaving a margin
//  so the item is never drawn clipped off the screen edges. The y range starts
//  below the surface so items don't appear behind the on-screen HUD.
// ─────────────────────────────────────────────────────────────────────────────
static void place_collectible(float &x, float &y, int type)
{
        string bmp   = collectible_bitmap(type);
    float  scale = collectible_scale(type);
    float  w     = scaled_width(bmp, scale);
    float  h     = scaled_height(bmp, scale);

    // centre-scale shift (where the visible item actually appears)
    float native_w = (float)bitmap_width(bitmap_named(bmp));
    float native_h = (float)bitmap_height(bitmap_named(bmp));
    float shift_x  = native_w * (1.0f - scale) / 2.0f;
    float shift_y  = native_h * (1.0f - scale) / 2.0f;

    // pick a random VISIBLE position that fits on screen
    int vis_min_x = 10;
    int vis_max_x = (int)(WINDOW_WIDTH - w - 10);
    int vis_min_y = 200;
    int vis_max_y = (int)(WINDOW_HEIGHT - h - 40);

    if (vis_max_x < vis_min_x) vis_max_x = vis_min_x;
    if (vis_max_y < vis_min_y) vis_max_y = vis_min_y;

    float vis_x = (float)(rnd(vis_max_x - vis_min_x) + vis_min_x);
    float vis_y = (float)(rnd(vis_max_y - vis_min_y) + vis_min_y);

    // convert visible position back to draw position
    x = vis_x - shift_x;
    y = vis_y - shift_y;
}
 
//  Which zone band a y position falls into (0 = shallow, 1 = mid, 2 = deep).
static int zone_of_y(float y, const Zone zones[3])
{
    for (int i = 0; i < 3; i++)
        if (y >= zones[i].depth_start && y < zones[i].depth_end)
            return i;
    return 2;
}
 
//  Create one creature of the given type at depth y, moving in `direction`
//  (+1 right, -1 left) at `speed` pixels per second. The bitmap, scale and
//  danger flag are chosen from the type. Fish are active straight away;
//  dangerous creatures start dormant and are woken later (see initialise).
// 
static Creature make_creature(int type, float y, int direction, float speed)
{
    Creature c;
    c.type           = type;
    c.move_direction = direction;
    c.y              = y;
    c.speed          = speed;
    c.x              = (float)rnd(WINDOW_WIDTH);
 
    if (type == FISH)           { c.bitmap_name = "fish";      c.scale = FISH_SCALE;    c.dangerous = false; }
    else if (type == JELLYFISH) { c.bitmap_name = "jellyfish"; c.scale = JELLY_SCALE;   c.dangerous = true;  }
    else if (type == OCTOPUS)   { c.bitmap_name = "octopus";   c.scale = OCTOPUS_SCALE; c.dangerous = true;  }
    else                        { c.bitmap_name = "shark";     c.scale = SHARK_SCALE;   c.dangerous = true;  }
 
    c.active     = !c.dangerous;   // fish are in play immediately
    c.entered    = !c.dangerous;   // fish begin on-screen; predators swim in on wake
    c.home_zone  = 0;              // set properly in initialise once zones exist
    c.wake_depth = 0.0f;           // set properly in initialise once zones exist
 
    return c;
}
 
// ─────────────────────────────────────────────────────────────────────────────
//  Load all the images and set up a fresh game: the diver, the three ocean
//  zones, every creature, and the collectibles. Called once at startup and
//  again by reset() for each new game.
// ─────────────────────────────────────────────────────────────────────────────
void Game::initialise()
{
    quit_requested = false;
 
    // ── Load the bitmaps (each given a short name we use when drawing) ────
    load_bitmap("diver", "diver.png");
    load_bitmap("fish", "fish.png");
    load_bitmap("shark", "shark.png");
    load_bitmap("jellyfish", "jellyfish.png");
    load_bitmap("octopus", "octopus.png");
    load_bitmap("coin", "coin.gif");
    load_bitmap("bubble", "bubble.png");
 
    // ── Set up the diver ──────────────────────────────────────────────────
    state.diver.x            = WINDOW_WIDTH / 2;
    state.diver.y            = 100;
    state.diver.health       = 100;
    state.diver.oxygen_level = 100.0f;
    state.diver.score        = 0;
    state.diver.speed        = 4.0f;
    state.diver.state        = SWIMMING;
    state.diver.hit_cooldown = 0.0f;
 
    // ── Safe defaults ─────────────────────────────────────────────────────
    state.popup_count       = 0;
    state.current_zone      = 0;
    state.game_over_screen  = false;
    // NOTE: high_score is intentionally NOT reset here (reset() preserves it).
 
    // ── Zones (depth bands down the screen) ───────────────────────────────
    //  Deep zone start pushed shallower (440) and split in feel by creature
    //  placement: sharks patrol the UPPER deep, octopuses lurk in the LOWER
    //  deep. So we meet sharks first, and only face octopuses if we descend
    //  past them — they're no longer hidden directly behind the sharks.
    state.zones[0] = {0,   240, rgb_color(0, 105, 148), 2.5f};    // shallow
    state.zones[1] = {240, 420, rgb_color(0, 50, 100),  4.5f};    // mid
    state.zones[2] = {420, WINDOW_HEIGHT, rgb_color(0, 18, 55), 6.5f}; // deep
 
    //  Creatures 
    // Fish are everywhere and harmless. The dangerous ones come in order as we
    // go deeper: jellyfish in the mid water, then sharks, then octopuses.
    int count = 0;
    // Harmless fish, spread across all depths.
    state.creatures[count++] = make_creature(FISH, 130.0f,  1, 85.0f);
    state.creatures[count++] = make_creature(FISH, 190.0f, -1, 95.0f);
    state.creatures[count++] = make_creature(FISH, 260.0f,  1, 70.0f);
    state.creatures[count++] = make_creature(FISH, 330.0f, -1, 90.0f);
    state.creatures[count++] = make_creature(FISH, 390.0f,  1, 80.0f);
    state.creatures[count++] = make_creature(FISH, 450.0f, -1, 100.0f);
    state.creatures[count++] = make_creature(FISH, 510.0f,  1, 75.0f);
    state.creatures[count++] = make_creature(FISH, 580.0f, -1, 110.0f);
    // Jellyfish (drain health) — mid water.
    state.creatures[count++] = make_creature(JELLYFISH, 300.0f,  1, 55.0f);
    state.creatures[count++] = make_creature(JELLYFISH, 400.0f, -1, 50.0f);
    state.creatures[count++] = make_creature(JELLYFISH, 430.0f,  1, 60.0f);
    // Sharks (instant death) — fast, met first in the deep zone.
    state.creatures[count++] = make_creature(SHARK, 470.0f,  1, 140.0f);
    state.creatures[count++] = make_creature(SHARK, 520.0f, -1, 150.0f);
    // Octopuses (instant death) — woken only after the sharks .
    state.creatures[count++] = make_creature(OCTOPUS, 370.0f,  1, 55.0f);
    state.creatures[count++] = make_creature(OCTOPUS, 410.0f, -1, 50.0f);
    state.creature_count = count;
 
    // For each creature, record the zone it belongs to and the depth the diver
    // must reach for it to wake. Dangerous creatures stay dormant until then.
    for (int i = 0; i < state.creature_count; i++)
    {
        Creature &c = state.creatures[i];
 
        c.home_zone = zone_of_y(c.y, state.zones);
 
        // Octopuses count as deep-zone creatures even though they are drawn
        // higher up (their large sprite has to stay on screen).
        if (c.type == OCTOPUS)
            c.home_zone = 2;
 
        c.active  = !c.dangerous;
        c.entered = !c.dangerous;
 
        // Sharks wake at the top of the deep zone (y = 440). Octopuses wake a
        // little deeper (y = 480, still reachable by the diver) so they only
        // appear once the diver has pushed past the sharks.
        if (c.type == OCTOPUS)
            c.wake_depth = 500.0f;
        else
            c.wake_depth = (float)state.zones[c.home_zone].depth_start;
    }
 
    // ── Collectibles ──────────────────────────────────────────────────────
    //  The first 4 are coins and  last 3 oxygen bubbles.
    //  Each is given its point value and a random starting position.
    state.collectible_count = 9;
    for (int i = 0; i < state.collectible_count; i++)
    {
        if (i < 4)      state.collectibles[i].type = COIN;
        else            state.collectibles[i].type = OXYGEN_BUBBLE;
 
        if (state.collectibles[i].type == COIN)          state.collectibles[i].point_value = 10;
        else                                             state.collectibles[i].point_value = 0;
 
        place_collectible(state.collectibles[i].x,
                          state.collectibles[i].y,
                          state.collectibles[i].type);
        state.collectibles[i].is_collected = false;
    }
}
 
//  Start a brand-new game while keeping the best score so far. We work out the
//  high score first, rebuild everything with initialise(), then restore it.
void Game::reset()
{
    int best = state.high_score;
    if (state.diver.score > best)
        best = state.diver.score;
 
    initialise();
    state.high_score = best;
}
 
//  Returns true once the player has chosen to quit (so main can stop the loop).

bool Game::wants_to_quit()
{
    return quit_requested;
}
 
//  Advance the game by dt seconds (dt = time since the last frame). On the
//  game-over screen we only watch for SPACE (restart) or ESC (quit); otherwise
//  we run the normal per-frame update steps.

void Game::update(float dt)
{
    if (state.game_over_screen)
    {
        // On the game-over screen: SPACE restarts, ESC quits the whole game.
        if (key_typed(SPACE_KEY))
            reset();
        if (key_typed(ESCAPE_KEY))
            quit_requested = true;
        return;
    }
 
    // Normal play: advance everything by dt seconds, in a sensible order.
    state.current_zone = get_current_zone();  // where is the diver now?
    handle_input();                            // move the diver, handle quitting
    drain_oxygen(dt);                          // lose oxygen for this frame
    update_creatures(dt);                      // move creatures, wake/sleep them
    update_popups(dt);                         // float score popups upward
 
    // Count down the post-sting invulnerability timer.
    if (state.diver.hit_cooldown > 0)
        state.diver.hit_cooldown -= dt;
 
    check_collisions();                        // react to anything now touching
}
 
// ─────────────────────────────────────────────────────────────────────────────
void Game::draw()
{
    if (state.game_over_screen)
    {
        draw_game_over();
        return;
    }
 
    // Draw back-to-front: background first, then items, creatures, the diver on
    // top of them, then the floating popups and the HUD over everything.
    draw_background();
    draw_collectibles();
    draw_creatures();
    draw_diver();
    draw_popups();
    draw_hud();
}
 

void Game::draw_background()
{
    // Fill the whole window with this zone's colour (darker the deeper you go).
    color zone_color = state.zones[state.current_zone].background_color;
    fill_rectangle(zone_color, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
 
    // Draw a brighter "surface" strip near the top that shrinks as the diver
    // descends, then vanishes once they are deep enough.
    if (state.diver.y < 200)
    {
        int surface_strip_height = 60 - (int)(state.diver.y / 5);
        if (surface_strip_height > 0)
            fill_rectangle(rgb_color(0, 150, 180), 0, 0, WINDOW_WIDTH, surface_strip_height);
    }
}
 
// ─────────────────────────────────────────────────────────────────────────────
void Game::draw_diver()
{
    // Blink the diver while the post-sting timer is running, so the player can
    // see they were hurt (drawn on even frames, skipped on odd ones).
    bool visible = true;
    if (state.diver.hit_cooldown > 0)
        visible = ((int)(state.diver.hit_cooldown * 10) % 2 == 0);
 
    if (visible)
        draw_bitmap("diver",
                    state.diver.x,
                    state.diver.y,
                    option_scale_bmp(DIVER_SCALE, DIVER_SCALE));
}
 

//  Draw the heads-up display: oxygen bar, health bar, score and zone name.

void Game::draw_hud()
{
    // Oxygen bar (grey background, blue fill).
    fill_rectangle(COLOR_GRAY, 10, 15, 200, 20);
    fill_rectangle(COLOR_DEEP_SKY_BLUE, 10, 15, state.diver.oxygen_level * 2.0f, 20);
    draw_text("Oxygen", COLOR_WHITE, "arial", 14, 10, 37);
 
    // Health bar (green normally, red once health is low).
    color health_color = state.diver.health > 40
                             ? COLOR_LIME_GREEN
                             : rgb_color(220, 50, 50);
    fill_rectangle(COLOR_GRAY, 10, 60, 200, 20);
    fill_rectangle(health_color, 10, 60, (float)state.diver.health * 2.0f, 20);
    draw_text("Health", COLOR_WHITE, "arial", 14, 10, 82);
 
    // Score (top-right).
    draw_text("Score: " + to_string(state.diver.score),
              COLOR_WHITE, "arial", 16, WINDOW_WIDTH - 150, 15);
 
    // Current zone name (top-centre).
    string zone_name = state.current_zone == 0 ? "Shallow Water"
                       : state.current_zone == 1 ? "Mid Ocean"
                                                  : "Deep Ocean";
    draw_text("Zone: " + zone_name, COLOR_WHITE, "arial", 12, WINDOW_WIDTH / 2 - 55, 15);
}
 

//  Read the keyboard: arrow keys move the diver, ESC quits. Afterwards the
//  diver is kept inside the window edges.

void Game::handle_input()
{
    if (key_down(LEFT_KEY))  state.diver.x -= state.diver.speed;
    if (key_down(RIGHT_KEY)) state.diver.x += state.diver.speed;
    if (key_down(UP_KEY))    state.diver.y -= state.diver.speed;
    if (key_down(DOWN_KEY))  state.diver.y += state.diver.speed;
 
    if (key_typed(ESCAPE_KEY))
        quit_requested = true;
 
    // Clamp the diver by its VISIBLE hitbox (which already accounts for
    // centre-scaling) so it stops exactly at the screen edges, rather than
    // letting the invisible image padding slide off-screen.
    float hit_x, hit_y, hit_w, hit_h;
    hitbox_rect("diver", state.diver.x, state.diver.y, DIVER_SCALE, 1.0f,
                hit_x, hit_y, hit_w, hit_h);
    float pad_left = hit_x - state.diver.x;   // gap from draw-x to visible-left
    float pad_top  = hit_y - state.diver.y;   // gap from draw-y to visible-top
 
    if (hit_x < 0)                          
    {
        state.diver.x = -pad_left;
    }
    if (hit_x + hit_w > WINDOW_WIDTH)        
    { 
        state.diver.x = WINDOW_WIDTH  - hit_w - pad_left;
    }
    if (hit_y < 0)                          
    {   
        state.diver.y = -pad_top;
    }
    if (hit_y + hit_h > WINDOW_HEIGHT)    
    {
     state.diver.y = WINDOW_HEIGHT - hit_h - pad_top;

    }   
}
 

//  Reduce oxygen for this frame at the current zone's drain rate. Running out
//  of oxygen kills the diver.

void Game::drain_oxygen(float dt)
{
    float drain_rate = state.zones[state.current_zone].oxygen_drain_rate;
    state.diver.oxygen_level -= drain_rate * dt;
 
    if (state.diver.oxygen_level <= 0.0f)
    {
        state.diver.oxygen_level = 0.0f;
        state.diver.state = DEAD;
    }
}
 
//  Work out which zone the diver is currently in, from their depth (y).
int Game::get_current_zone()
{
    // Above the first zone (right at the surface) counts as shallow.
    if (state.diver.y < state.zones[0].depth_start)
        return 0;
 
    for (int i = 0; i < 3; i++)
    {
        if (state.diver.y >= state.zones[i].depth_start &&
            state.diver.y < state.zones[i].depth_end)
            return i;
    }
    return 2;   // below every band counts as deep
}
 
//  Is this creature currently in play? Fish always are. Dangerous creatures are
//  only active once the diver has dived to their wake depth (see update_creatures
//  and wake_creature), and they go dormant again if the diver swims back up.

bool Game::is_creature_active(const Creature &c)
{
    return c.active;
}
 
//  Wake a dormant dangerous creature by placing it just off a screen edge and
//  pointing it inward, so it visibly swims in rather than appearing on top of
//  the diver. It enters from the side farther from the diver for fair warning.

void Game::wake_creature(Creature &c)
{
    c.active = true;
 
    float full_w = scaled_width(c.bitmap_name, c.scale);
 
    bool diver_on_left = state.diver.x < WINDOW_WIDTH / 2.0f;
    if (diver_on_left)
    {
        c.x = (float)WINDOW_WIDTH;   // just past the right edge
        c.move_direction = -1;       // swim left, toward the diver
    }
    else
    {
        c.x = -full_w;               // just past the left edge
        c.move_direction = 1;        // swim right, toward the diver
    }
}
 
//  Each frame: wake or sleep dangerous creatures based on the diver's depth,
//  then move the active ones, bouncing them off the screen edges. Movement uses
//  each creature's visible artwork (not its padded image) so it never appears
//  to vanish off an edge.

void Game::update_creatures(float dt)
{
    for (int i = 0; i < state.creature_count; i++)
    {
        Creature &c = state.creatures[i];
 
        // A dangerous creature is active only while the diver is at or below its
        // wake depth. Rising above it sends the creature dormant again (it
        // belongs to that depth). Fish are never dangerous, so they stay active.
        if (c.dangerous)
        {
            if (!c.active && state.diver.y >= c.wake_depth)
            {
                // Diver reached its depth: wake it, entering from a screen edge.
                wake_creature(c);
            }
            else if (c.active && state.current_zone < c.home_zone)
            {
             c.active  = false;
             c.entered = false;
            }
        }
 
        // Still dormant? Skip entirely (no move, no draw, no collision).
        if (!c.active)
            continue;
 
        // Move horizontally this frame.
        c.x += c.move_direction * c.speed * dt;
 
        // Find the creature's VISIBLE rectangle (artwork only, padding removed)
        // so edge checks use where the sprite really appears on screen.
        float vis_x, vis_y, vis_w, vis_h;
        hitbox_rect(c.bitmap_name, c.x, c.y, c.scale, 1.0f, vis_x, vis_y, vis_w, vis_h);
 
        float pad_left = vis_x - c.x;   // gap from draw-x to visible-left
        float pad_top  = vis_y - c.y;   // gap from draw-y to visible-top
 
        // A just-woken creature starts off-screen and swims inward. We must not
        // bounce it back out before it has fully entered. Once the whole sprite
        // is inside the window we mark it "entered"; from then on it bounces off
        // both edges normally and can never swim off and vanish.
        bool fully_on_screen = (vis_x >= 0) && (vis_x + vis_w <= WINDOW_WIDTH);
        if (fully_on_screen)
            c.entered = true;
 
        if (c.entered)
        {
            // Normal bounce at the visible left/right edges.
            if (vis_x + vis_w > WINDOW_WIDTH)
            {
                c.x = WINDOW_WIDTH - vis_w - pad_left;
                c.move_direction = -1;
            }
            else if (vis_x < 0)
            {
                c.x = -pad_left;
                c.move_direction = 1;
            }
        }
        else
        {
            // Still entering: keep heading inward no matter how far off-screen it
            // spawned (past the right edge -> move left; past the left -> right).
            if (vis_x >= WINDOW_WIDTH)        c.move_direction = -1;
            else if (vis_x + vis_w <= 0)     c.move_direction = 1;
            // If it has begun overlapping the screen but isn't fully in yet,
            // leave its direction alone so it keeps entering.
        }
 
        // Vertical safety clamp so nothing hangs off the top or bottom edge.
        if (vis_y < 0)
            c.y = -pad_top;
        if (vis_y + vis_h > WINDOW_HEIGHT)
            c.y = WINDOW_HEIGHT - vis_h - pad_top;
    }
}
 
//  Draw every active creature. Dormant ones (not yet woken) are skipped.
void Game::draw_creatures()
{
    for (int i = 0; i < state.creature_count; i++)
    {
        if (!is_creature_active(state.creatures[i]))
            continue;
 
        draw_bitmap(state.creatures[i].bitmap_name,
                    state.creatures[i].x,
                    state.creatures[i].y,
                    option_scale_bmp(state.creatures[i].scale,
                                     state.creatures[i].scale));
    }
}
 
//  Draw every collectible that has not been picked up yet.

void Game::draw_collectibles()
{
    for (int i = 0; i < state.collectible_count; i++)
    {
        if (state.collectibles[i].is_collected)
            continue;
 
        string bmp   = collectible_bitmap(state.collectibles[i].type);
        float  scale = collectible_scale(state.collectibles[i].type);
 
        draw_bitmap(bmp,
                    state.collectibles[i].x,
                    state.collectibles[i].y,
                    option_scale_bmp(scale, scale));
    }
}
 

//  Add a floating label at (x, y). A positive `points` shows "+N"; otherwise it
//  shows "+O2" for an oxygen pickup. Ignored if we already have the maximum.
void Game::add_popup(float x, float y, int points)
{
    if (state.popup_count >= MAX_POPUPS)
        return;
 
    Popup &p = state.popups[state.popup_count];
    p.x        = x;
    p.y        = y;
    p.text     = points > 0 ? "+" + to_string(points) : "+O2";
    p.lifetime = 1.5f;   // seconds the label stays visible
    state.popup_count++;
}
 
//  Move each popup upward and count down its lifetime, then remove any that
//  have expired. Removal shuffles later popups down one slot to fill the gap.
void Game::update_popups(float dt)
{
    for (int i = 0; i < state.popup_count; i++)
    {
        state.popups[i].y        -= 40.0f * dt;   // drift upward
        state.popups[i].lifetime -= dt;
    }
 
    for (int i = 0; i < state.popup_count; i++)
    {
        if (state.popups[i].lifetime <= 0)
        {
            // Shift every later popup down by one, then shrink the count. We
            // re-check the same index next loop because a new popup now sits here.
            for (int j = i; j < state.popup_count - 1; j++)
                state.popups[j] = state.popups[j + 1];
            state.popup_count--;
            i--;
        }
    }
}
 
//  Draw the floating popups (cyan for oxygen, yellow for points).
void Game::draw_popups()
{
    for (int i = 0; i < state.popup_count; i++)
    {
        color text_color = (state.popups[i].text == "+O2") ? COLOR_CYAN : COLOR_YELLOW;
        draw_text(state.popups[i].text, text_color, "arial", 16,
                  state.popups[i].x, state.popups[i].y);
    }
}
 

//  Check everything the diver might be touching this frame: dangerous creatures
//  (which hurt or kill) and collectibles (which score points or refill oxygen).
//  If the diver dies here, the game-over screen is switched on at the end.
void Game::check_collisions()
{
    // ── Diver vs creatures ────────────────────────────────────────────────
    for (int i = 0; i < state.creature_count; i++)
    {
        Creature &c = state.creatures[i];
 
        // A dormant creature (not yet woken) can't be touched.
        if (!is_creature_active(c))
            continue;
 
        // Both hitboxes use only the visible artwork, so collisions match what
        // the player sees.
        if (!sprites_collide(
                "diver", state.diver.x, state.diver.y, DIVER_SCALE, 1.0f,
                c.bitmap_name, c.x, c.y, c.scale, 1.0f))
        {
            continue;
        }
 
        if (c.type == JELLYFISH)
        {
            // Jellyfish drain health, but only once per cooldown window so a
            // single brush doesn't drain everything instantly.
            if (state.diver.hit_cooldown <= 0)
            {
                state.diver.health -= 20;
                state.diver.hit_cooldown = 2.0f;   // brief invulnerability
                if (state.diver.health <= 0)
                {
                    state.diver.health = 0;
                    state.diver.state = DEAD;
                    break;
                }
            }
        }
        else if (c.type == SHARK || c.type == OCTOPUS)
        {
            // Predators kill instantly.
            state.diver.state = DEAD;
            break;
        }
        // FISH are harmless — nothing happens.
    }
 
    // Diver vs collectibles 
    // Skip this if the diver just died, so you can't grab items on a fatal frame.
    if (state.diver.state != DEAD)
    {
        for (int i = 0; i < state.collectible_count; i++)
        {
            if (state.collectibles[i].is_collected)
                continue;
 
            string coll_bmp   = collectible_bitmap(state.collectibles[i].type);
            float  coll_scale = collectible_scale(state.collectibles[i].type);
 
            if (sprites_collide(
                    "diver", state.diver.x, state.diver.y, DIVER_SCALE, 1.0f,
                    coll_bmp, state.collectibles[i].x, state.collectibles[i].y,
                    coll_scale, PICKUP_BONUS))
            {
                if (state.collectibles[i].type == COIN)
                {
                    // Coins add points and show a "+N" popup.
                    state.diver.score += state.collectibles[i].point_value;
                    add_popup(state.collectibles[i].x,
                              state.collectibles[i].y,
                              state.collectibles[i].point_value);
                }
                else // OXYGEN_BUBBLE
                {
                    // Bubbles refill oxygen (capped at 100) and show "+O2".
                    state.diver.oxygen_level += 30.0f;
                    if (state.diver.oxygen_level > 100.0f)
                        state.diver.oxygen_level = 100.0f;
                    add_popup(state.collectibles[i].x,
                              state.collectibles[i].y, 0);
                }
 
                // Move the item to a new random spot so there is always
                // something left to collect.
                place_collectible(state.collectibles[i].x,
                                 state.collectibles[i].y,
                                 state.collectibles[i].type);
            }
        }
    }
 
    //  Game over 
    // Every way of dying (oxygen, jellyfish, predator) ends up here, so the
    // high score is updated and the end screen is shown in one place.
    if (state.diver.state == DEAD)
    {
        if (state.diver.score > state.high_score)
            state.high_score = state.diver.score;
        state.game_over_screen = true;
    }
}
 
//  Draw the game-over screen: a panel with the final score, the best score, the
//  cause of death, and the keys to play again or quit.
void Game::draw_game_over()
{
    fill_rectangle(rgb_color(0, 10, 30), 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
 
    fill_rectangle(rgb_color(0, 40, 80),   WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 - 180, 400, 360);
    draw_rectangle(rgb_color(0, 150, 180), WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 - 180, 400, 360);
 
    draw_text("GAME OVER", rgb_color(220, 50, 50), "arial", 36,
              WINDOW_WIDTH / 2 - 110, WINDOW_HEIGHT / 2 - 160);
 
    draw_line(rgb_color(0, 150, 180),
              WINDOW_WIDTH / 2 - 180, WINDOW_HEIGHT / 2 - 110,
              WINDOW_WIDTH / 2 + 180, WINDOW_HEIGHT / 2 - 110);
 
    draw_text("Score:      " + to_string(state.diver.score),
              COLOR_WHITE, "arial", 20, WINDOW_WIDTH / 2 - 120, WINDOW_HEIGHT / 2 - 90);
 
    draw_text("Best Score: " + to_string(state.high_score),
              rgb_color(255, 215, 0), "arial", 20, WINDOW_WIDTH / 2 - 120, WINDOW_HEIGHT / 2 - 55);
 
    string cause = state.diver.oxygen_level <= 0 ? "You ran out of oxygen!"
                   : state.diver.health <= 0  ? "A jellyfish stung you one too many times!"
                                                   : "A predator got you!";
    draw_text(cause, rgb_color(180, 180, 200), "arial", 14,
              WINDOW_WIDTH / 2 - 130, WINDOW_HEIGHT / 2 - 15);
 
    draw_line(rgb_color(0, 150, 180),
              WINDOW_WIDTH / 2 - 180, WINDOW_HEIGHT / 2 + 20,
              WINDOW_WIDTH / 2 + 180, WINDOW_HEIGHT / 2 + 20);
 
    draw_text("SPACE  -  Play Again", COLOR_WHITE, "arial", 16, WINDOW_WIDTH / 2 - 90, WINDOW_HEIGHT / 2 + 40);
    draw_text("ESC    -  Quit", rgb_color(180, 180, 200), "arial", 16, WINDOW_WIDTH / 2 - 90, WINDOW_HEIGHT / 2 + 70);
}


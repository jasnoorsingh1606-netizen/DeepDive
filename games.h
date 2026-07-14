 
#include "types.h"


// ─────────────────────────────────────────────────────────────────────────────
class Game
{
public:
    GameState state;
 
    void initialise();      // load bitmaps and set up a fresh game
    void reset();           // start a new game, keeping the high score
    void update(float dt);  // advance the game by dt seconds
    void draw();            // draw the current frame
 
    bool wants_to_quit();   // true once the player chooses to quit
 
private:
    // Drawing helpers (one per visual part of the screen).
    void draw_background();
    void draw_diver();
    void draw_hud();
    void draw_creatures();
    void draw_collectibles();
    void draw_popups();
    void draw_game_over();
 
    // Game-logic helpers.
    void handle_input();
    void drain_oxygen(float dt);
    void update_creatures(float dt);
    void update_popups(float dt);
    void check_collisions();
 
    void add_popup(float x, float y, int points);
    int  get_current_zone();
    bool is_creature_active(const Creature &c);
    void wake_creature(Creature &c);
 
    bool quit_requested = false;
};
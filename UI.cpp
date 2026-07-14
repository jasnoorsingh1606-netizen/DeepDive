#include "splashkit.h"
#include "games.h"

int main()
{
    open_window("DeepDive", WINDOW_WIDTH, WINDOW_HEIGHT);

    Game game; 
    game.initialise();

    load_font("title_font", "gothic.ttf");

    // ── Instructions screen ──────────────────────────────────────────────
    bool instructions_done = false;
    while (!quit_requested() && !instructions_done)
    {
        process_events();

        clear_screen(rgb_color(0, 18, 55));

        draw_text("D E E P D I V E", rgb_color(120, 90, 0), "title_font", 48,
                  WINDOW_WIDTH / 2 - 208, 30);
        
        
        draw_text("D E E P D I V E", rgb_color(255, 215, 0), "title_font", 48,
                  WINDOW_WIDTH / 2 - 210, 28);
        // divider
        draw_line(rgb_color(0, 150, 180),
                  WINDOW_WIDTH / 2 - 300, 115,
                  WINDOW_WIDTH / 2 + 300, 115);

        // controls
        draw_text("CONTROLS", rgb_color(0, 150, 180), "arial", 16,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 140);
        draw_text("Arrow Keys   -   Move the diver", COLOR_WHITE, "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 115);
        draw_text("ESC          -   Quit the game",  COLOR_WHITE, "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 92);

        // divider
        draw_line(rgb_color(0, 150, 180),
                  WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 - 68,
                  WINDOW_WIDTH / 2 + 200, WINDOW_HEIGHT / 2 - 68);

        // goal
        draw_text("GOAL", rgb_color(0, 150, 180), "arial", 16,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 50);
        draw_text("Collect coins and oxygen bubbles.", COLOR_WHITE, "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 26);
        draw_text("Survive as long as possible.",     COLOR_WHITE, "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 - 3);

        // divider
        draw_line(rgb_color(0, 150, 180),
                  WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 + 22,
                  WINDOW_WIDTH / 2 + 200, WINDOW_HEIGHT / 2 + 22);

        // dangers
        draw_text("DANGERS", rgb_color(0, 150, 180), "arial", 16,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 + 40);
        draw_text("Jellyfish   -   Drains health (survivable)",   COLOR_WHITE,          "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 + 64);
        draw_text("Shark       -   Instant death",                rgb_color(220, 80, 80), "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 + 87);
        draw_text("Octopus     -   Instant death (lurks deeper)", rgb_color(220, 80, 80), "arial", 13,
                  WINDOW_WIDTH / 2 - 190, WINDOW_HEIGHT / 2 + 110);

        // divider
        draw_line(rgb_color(0, 150, 180),
                  WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 + 136,
                  WINDOW_WIDTH / 2 + 200, WINDOW_HEIGHT / 2 + 136);

        // flashing start prompt
        if ((int)(current_ticks() / 500) % 2 == 0)
            draw_text("PRESS SPACE TO DIVE IN", rgb_color(0, 220, 180), "arial", 15,
                      WINDOW_WIDTH / 2 - 115, WINDOW_HEIGHT / 2 + 155);

        refresh_screen(60);

        if (key_typed(SPACE_KEY))
            instructions_done = true;
        if (key_typed(ESCAPE_KEY))
            break;
    }
    // ── End of instructions screen ───────────────────────────────────────

    // ── Main game loop ───────────────────────────────────────────────────
    while (!quit_requested() && !game.wants_to_quit())
    {
        process_events();

        

        float dt = 1.0f / 60.0f;
        game.update(dt);

        clear_screen(COLOR_BLACK);
        game.draw();
        refresh_screen(60);
    }

    close_all_windows();
    return 0;
}

#pragma once

namespace nexas {

// The size of the game's picture, System.dat's screen size. Every position the player draws at is in it. One game is
// open at a time: Engine::open sets it. 800 x 600 for all games up to Majikoi A, 1280 x 720 from Parfait Remake on.
struct ScreenSize {
    static inline int width = 800, height = 600;
    static inline double w = 800, h = 600; // the same, for sums of doubles
    static void set(int new_width, int new_height) {
        w = width = new_width;
        h = height = new_height;
    }
};

} // namespace nexas

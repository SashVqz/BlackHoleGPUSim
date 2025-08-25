#include "Engine.h"

int main() {
    constexpr int WIDTH = 1200;
    constexpr int HEIGHT = 1000;

    Engine blackHoleSim(WIDTH, HEIGHT);
    blackHoleSim.run();

    return 0;
}
#include "Game.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <string>
#include <ctime>

void TheGame::init() {
    x_ = 0.0f;
    vx_ = 3.0f;
    std::cout << "TheGame::init()\n";
}

//demo vars
void TheGame::update(float dtSeconds) {
    x_ += vx_ * dtSeconds;
    if (x_ > 10.0f) { x_ = 10.0f; vx_ = -std::abs(vx_); }
    if (x_ < 0.0f)  { x_ = 0.0f;  vx_ =  std::abs(vx_); }
}

void TheGame::fixedUpdate(float dtSeconds) {
    //here so all fields are implemented
}

// this is a fun little move bar thing so I can see that something is actually happening while 
// testing this
void TheGame::render() {
    int cols = 40;
    int pos = static_cast<int>(std::round((x_ / 10.0f) * (cols - 1)));
    std::string bar(cols, '.');
    if (pos >= 0 && pos < cols) bar[pos] = '#';
    std::cout << "\r[render] x=" << std::fixed << std::setprecision(2) << x_
              << "  " << bar << std::flush;
}

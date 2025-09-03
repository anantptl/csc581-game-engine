#pragma once

class Physics {
    public:

    //Use these functions to set and get the gravity variable to apply to entities
    static void setGravity(const int gravity) {gravityWeight = gravity;};
    static int getGravity() {return gravityWeight;};

    private:
    static int gravityWeight;
};
# Milestone 3 - Individual Game Component
Anant Patel (apatel29)

## Controls<br>
Key | Action
--  | --
`W`  | Move up/Jump
`A`  | Move right
`S`  | Move down
`D`  | Move right
`Q`  | Change scaling method

## Other Behaviors<br>
### Static/Moving Platforms
I have created three platforms. The first one is a moving platform that moves horizontally in the world. The second moves vertically in the world. The third and final platform is a static platform that is in the air.

### Spawn Zones
The player is initially spawned at `(x = 300.0f, y = 100.0f)`. I use this same spawn point for whenever I respawn the player.

### Death Zones
To "die", the player can choose to fall off the main platform and be teleported back to their initial spawn point. To do this, I simply check if the player is greater than `y = 1000.0f`. If so, then the entity coordinates are updated to the spawn position.

### Side-Scrolling Boundaries
Instead of the side-scrolling boundaries, I implemented a camera system that centers the player on the screen. This applies whenever they move vertically or horizontally in the world space. I did this instead of the side-scrolling behavior because this felt more intuitive and it allows for the player to see more vertically.

## Running the Code
1. First, create the build folder under `AnantGame/` and then navigate to `AnantGame/build`. 
2. On Windows, I run this command: `cmake -G "MinGW Makefiles" ..; cmake --build .`. Use the method that best suits your platform.
3. In once compiled, in your terminal, run `./server.exe`. This launches the headless server where clients can connect to.
4. In another terminal, run `./client.exe`. This should launch a client where you can then interact with the game.
5. Fullscreen the game or use the scaling feature (`Q`) to see the camera center the player.
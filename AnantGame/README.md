# Anant's Game

Welcome to my game. Currently, it implements some basic behaviors and movement.

## Controls<br>
Key | Action
--  | --
W   | Move up/Jump
A   | Move right
S   | Move down
D   | Move right
Q   | Change scaling method

## Other Behaviors<br>
I have created three platforms. The first one is a moving platform that moves horizontally in the world. The second moves vertically in the world. The final platform is a static platform that is in the air.

The player can choose to fall off the main platform and be teleported back to their initial spawn point. To do this, I simply check if the player is greater than 1000.0f in the Y direction. If so, then the entity coordinates are updated to the original spawn position.
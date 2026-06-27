# Centipede SFML Arcade Game

A complete C++ recreation of the classic Centipede arcade game using SFML graphics and audio.

![Centipede gameplay](docs/gameplay.png)

## Features

- Grid-based player and enemy movement
- Projectile, mushroom, player, and centipede collisions
- Progressive rounds and increasing speed
- Lives, scoring, pause, and game-over states
- Music and gameplay sound effects
- Persistent top-five leaderboard

## Build and Run on macOS

Install SFML with Homebrew, then run:

```bash
g++ -std=c++17 Centipede.cpp \
  -I/opt/homebrew/include \
  -L/opt/homebrew/lib \
  -o sfml-app \
  -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
./sfml-app
```


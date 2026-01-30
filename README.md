# C/SDL2 Endless Runner (Horse vs. Cacti)

A 2D endless runner built in C using SDL2.

## Technical Specs
- **Language**: C99
- **Logical Resolution**: 800x400
- **Scaling**: 1.5x (Window: 1200x600)
- **Libraries**: SDL2, SDL_image, SDL_ttf

## How to Build
Ensure you have the SDL2 development libraries installed.

### On Ubuntu/Debian:
```bash
sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev
```

### Build:
```bash
make
```

### Run:
```bash
./runner
```

## Controls
- **Space**: Jump
- **ESC**: Quit

## Assets
Place your image assets in the `assets/` directory:
- `horse_run1.png`
- `horse_run2.png`
- `cactus.png`
- `ground_strip.png`

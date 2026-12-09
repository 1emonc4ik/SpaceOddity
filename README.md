# SpaceOddity: an interactive hub of 2D physics demos in C++

SpaceOddity is a small program for **seeing how physics works**. You open a menu, pick a topic, change one parameter with the keyboard or the mouse, and watch the result immediately, with the important numbers shown on the screen. Every topic also has a written explanation that you can read in the menu before you start the demo.

It is written in **C++17** with the **SFML 3** library and was made as the final project of the course *Computer Programming (4-CPR-10-386)*, Central Asian University, Fall 2026-2027.

![The launcher menu](docs/screenshots/launcher.png)

## Topics

| Topic | What it shows | Things you can change |
|-------|---------------|-----------------------|
| **Projectile motion** | A parabola made of a constant horizontal speed and a vertical motion under gravity | Launch angle, launch speed, gravity (Earth, Mars, Jupiter) |
| **Conway's Game of Life** | Complex behaviour that grows out of four simple rules | Draw and erase cells with the mouse, pause, step, random start, glider, speed |
| **Refraction of light** | Snell's law, total internal reflection and partial reflection | Aim of the beam (mouse), air / water / glass / diamond, swap the two materials |
| **Doppler effect** | Wavefronts squeezed in front of a moving source and stretched behind it; the Mach cone | Source speed (Mach number), emission rate |
| **RC circuit** | Charging and discharging of a capacitor, the time constant, live voltage and current graphs | Resistance, capacitance, the switch |

## Screenshots

| | |
|---|---|
| ![Projectile motion](docs/screenshots/projectile.png) | ![Game of Life](docs/screenshots/game_of_life.png) |
| Projectile motion | Game of Life |
| ![Refraction](docs/screenshots/refraction.png) | ![Doppler effect](docs/screenshots/doppler.png) |
| Refraction (total internal reflection) | Doppler effect (Mach 1.5) |
| ![RC circuit](docs/screenshots/rc_circuit.png) | ![Error message in the menu](docs/screenshots/launcher_error.png) |
| RC circuit | The menu handling a missing demo |

## Requirements

- A Linux computer with a C++17 compiler (`g++`)
- The **SFML 3** library (version 3 is required: the code does not compile with SFML 2)
- The **DejaVu Sans** font

### Arch Linux

```bash
sudo pacman -S base-devel sfml ttf-dejavu
```

### Other Linux distributions

- Many distributions still package only SFML 2 (for example Ubuntu 24.04). In that case, build SFML 3 from source by following the instructions at <https://www.sfml-dev.org/>.
- The programs load the font from `/usr/share/fonts/TTF/DejaVuSans.ttf`, which is the Arch Linux location. If your system keeps it somewhere else (on Debian and Ubuntu it is `/usr/share/fonts/truetype/dejavu/`), create a link once:

```bash
sudo mkdir -p /usr/share/fonts/TTF
sudo ln -s /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf /usr/share/fonts/TTF/DejaVuSans.ttf
```

### Windows

A Windows version has not been tested yet. See *Future work* below.

## Compile and run

```bash
git clone https://github.com/<your-username>/SpaceOddity.git
cd SpaceOddity
./build.sh
```

`build.sh` compiles the launcher and every topic, and then starts the menu. It only rebuilds files that changed. If a topic does not compile, the others are still built and the error is printed.

| Command | What it does |
|---------|--------------|
| `./build.sh` | Build what changed, then start the menu |
| `./build.sh -f` | Rebuild everything, then start the menu |
| `./launcher/launcher` | Start the menu again without building |

To build one program by hand (for example the refraction demo):

```bash
g++ -std=c++17 topics/refraction/demo.cpp -o topics/refraction/demo -lsfml-graphics -lsfml-window -lsfml-system
```

The launcher and the demos open **fullscreen** at your screen resolution. Press **Esc** inside a demo to return to the menu, and **Esc** in the menu to quit.

## How to use it

### The menu

| Input | Action |
|-------|--------|
| Up / Down, or a mouse click | Choose a topic (its explanation appears on the right) |
| Enter | Start the demo of the chosen topic |
| PageUp / PageDown, mouse wheel | Scroll a long explanation |
| F5 | Reload the topics folder (shows a topic you just added) |
| Esc | Quit |

### Controls and sample inputs

**Projectile motion**

| Key | Action |
|-----|--------|
| Up / Down | Angle (0 to 90 degrees) |
| Left / Right | Speed (1 to 60 m/s) |
| 1 / 2 / 3 | Gravity: Earth (9.81), Mars (3.72), Jupiter (24.79 m/s²) |
| R | Launch again |

Sample inputs:
- 45 degrees and 20 m/s on Earth: the ball lands about **40.8 m** away after about **2.9 s** and reaches about **10.2 m** in height.
- Compare **30** and **60 degrees** with the same speed: the range is the same.
- Double the speed to 40 m/s: the range becomes four times longer.
- Press **2** (Mars) and launch again: the same throw flies much farther.

**Conway's Game of Life**

| Input | Action |
|-------|--------|
| Left / right mouse button | Draw / erase cells (hold and drag) |
| Space | Pause or resume (the demo starts paused) |
| N | One generation |
| G | Place a glider under the mouse |
| R / C | Random start / clear |
| Up / Down | Speed (1 to 40 generations per second) |

Sample inputs:
- Draw a row of **3 cells** and press Space: it flips between horizontal and vertical (a *blinker*).
- Draw a **2 × 2 square**: it never changes (a *block*).
- Press **G**: a glider walks diagonally across the grid. The edges wrap around, so it comes back on the other side.

**Refraction of light**

| Input | Action |
|-------|--------|
| Hold the left mouse button in the upper half | Aim the beam |
| Left / Right | Change the angle by 1 degree |
| U / L | Change the upper / lower material |
| S | Swap the two materials |

Sample inputs:
- Air to water at 30 degrees: the beam bends to **22.1 degrees**.
- Press **S** (water to air) and raise the angle: above **48.8 degrees** the beam no longer leaves the water and the screen says *TOTAL INTERNAL REFLECTION*.
- Glass to air has a critical angle of **41.1 degrees**, diamond to air only **24.4 degrees**.

**Doppler effect**

| Key | Action |
|-----|--------|
| Up / Down | Source speed in steps of 0.1 Mach (0 to 2) |
| Left / Right | Wavefronts emitted per second (1 to 8) |
| 1 / 2 / 3 / 4 | Presets: Mach 0, 0.5, 1, 1.5 |
| Space / R | Pause / restart the run |

Sample inputs:
- Press **2** (Mach 0.5) with the default 2 Hz: the observer ahead hears **4.0 Hz** and the one behind **1.3 Hz**, and you can see the circles bunched up in front.
- Press **3** (Mach 1): the pitch ahead becomes infinite, because the waves pile up into a shock front.
- Press **4** (Mach 1.5): a Mach cone with a half-angle of about 42 degrees appears, and nothing is heard ahead before the source arrives.

**RC circuit**

| Key | Action |
|-----|--------|
| Space | Switch between charging (battery connected) and discharging (battery bypassed) |
| Up / Down | Resistance R (1 to 20 kΩ) |
| Left / Right | Capacitance C (10 to 250 µF) |
| 1 / 2 / 3 / 4 | Presets: time constant 0.5, 1, 2, 5 s |
| Enter | Empty the capacitor and clear the graphs |
| P | Pause |

Sample inputs:
- Press **2** (10 kΩ, 100 µF, so τ = 1 s): after 1 s the capacitor voltage is about **5.69 V**, which is 63 % of the 9 V battery.
- Wait about 5 s (voltage near 8.9 V), press **Space**, and wait 1 s: the voltage falls to about **3.3 V**, and the current graph goes below zero.
- Press **4** (τ = 5 s) and compare how slowly the curve rises.

### Invalid and unusual input

- Parameters are kept inside valid ranges. For example, holding Up in the projectile demo stops at 90 degrees, the Doppler Mach number stops at 2.0, and R and C stop at their limits.
- If a topic has not been built yet, pressing Enter on it shows a red message in the menu instead of crashing.
- If the `topics` folder is missing or empty, the menu shows an explanation message.
- The mouse can leave the window while drawing or placing a glider without causing an error.

## Project structure

```
SpaceOddity/
├── build.sh                 builds the launcher and every demo, then starts the menu
├── launcher/
│   └── main.cpp             the menu program
├── topics/
│   ├── projectile/          explanation.txt + demo.cpp
│   ├── game_of_life/        explanation.txt + demo.cpp
│   ├── refraction/          explanation.txt + demo.cpp
│   ├── doppler/             explanation.txt + demo.cpp
│   └── rc_circuit/          explanation.txt + demo.cpp
└── docs/
    └── screenshots/         pictures used in this README
```

The launcher is a separate program from the demos. It does not know what a demo contains: it scans `topics/`, reads each `explanation.txt` for the menu, and starts the program called `demo` in the folder you choose.

### Adding a new topic

1. Create a folder, for example `topics/pendulum/`.
2. Put an `explanation.txt` in it (the text shown in the menu) and a `demo.cpp` (a program that opens its own window and closes on Esc).
3. Run `./build.sh`, or press **F5** in the menu after building. The topic appears automatically, and the launcher code does not change.

## How it works

- **Game loop.** Every demo repeats the same loop about 60 times per second: measure the time since the last frame (`dt`), read the keyboard and mouse, update the physics by `dt`, and draw the frame.
- **Simulation and drawing are separate.** The physics lives in plain C++ functions and structs (for example `step()` for the Game of Life, `refract()`, the `World` struct for the Doppler demo and the `Circuit` struct for the RC circuit). They contain no graphics code, so they can be tested alone.
- **Numerical methods.** The projectile uses a simple Euler step. The RC circuit uses the exact exponential solution, which stays correct for any step size. The Doppler demo computes the exact time each wavefront reaches each observer.
- **C++ features used:** functions, loops, arrays and `std::vector` / `std::deque`, structs with member functions, file input (`std::ifstream`), `std::filesystem`, lambdas, pointers and `std::optional`, and the standard algorithms.

## Testing

The simulation code was compiled into separate test programs and compared with known values, for example:

- Game of Life: a block does not change, a blinker flips every generation, and a glider moves one cell diagonally every 4 generations.
- Refraction: air to water at 30 degrees gives 22.08 degrees, the critical angle of water is 48.75 degrees, and glass to air reflects totally above 41.14 degrees.
- RC circuit: after one time constant the capacitor is 63.2 % charged (5.689 V for a 9 V battery), and the result does not depend on the frame rate.
- Doppler: the spacing of wavefront arrivals matches the formulas at Mach 0, 0.5, 0.9 and 1.5.

The windows, keys and mouse were tested by hand. The full test tables are in the project report.

## Future work

- A double pendulum using the Runge-Kutta (RK4) method
- Collisions and air drag
- Sliders and buttons for the mouse
- Saving and loading settings from files
- A CMake build, a bundled font and a tested Windows version

## Use of AI tools

Parts of the source code, its comments and this documentation were drafted with the help of **Claude**, an AI assistant from Anthropic. The author chose the idea, the topics and the structure of the program, built and ran everything on a Linux laptop, tested it, and reported the problems that were then fixed. This is also stated in a comment at the top of every source file, as the course rules require.

## Credits

- [SFML](https://www.sfml-dev.org/) for windows, graphics and input
- [DejaVu fonts](https://dejavu-fonts.github.io/), which are free to use and share
- Inspired by the gravity simulation of [kavan010/gravity_sim](https://github.com/kavan010/gravity_sim); this project does not reuse its code

## Author

Akopyan Tigran, student ID 260550 (individual project) ;3

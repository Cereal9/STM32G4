# STM32G4
Bare-metal STM32G474 firmware for a large RC-style robot car. Register-level drivers (no HAL), FDCAN motor control, steering servo loop and power monitoring, built with Make and arm-none-eabi-gcc and tested in GitHub Actions CI.

Target board: **NUCLEO-G474RE** (STM32G474RE, Cortex-M4F, 170 MHz, 512 KB flash, 128 KB SRAM).

## Getting started

```bash
git clone --recursive https://github.com/Cereal9/STM32G4.git
```

Already cloned without `--recursive`? Fetch the CMSIS headers with `git submodule update --init`.

Tools: `arm-none-eabi-gcc`, `make` and `STM32_Programmer_CLI` (all in STM32CubeCLT), plus `clang-format`, `clangd`, `clang-tidy` and `cppcheck` for editing and linting.

Git hooks (formatting, whitespace and cppcheck on each commit), once per clone:

```bash
sudo apt install pre-commit && pre-commit install
```

| Command | What it does |
| --- | --- |
| `make` | Build `build/firmware.elf`, `.bin`, `.hex` and `.map` |
| `make flash` | Program the board over ST-LINK and reset it |
| `make size` | Show section sizes |
| `make format` | Format `src/` with clang-format |
| `make format-check` | Fail if anything needs formatting (CI runs this) |
| `make lint` | Run `make tidy` (clang-tidy) and `make cppcheck` on `src/` (CI runs both) |
| `make compile_commands.json` | Compile database for clangd |
| `make clean` | Remove `build/` |

Serial console: the ST-LINK virtual COM port (LPUART1, PA2/PA3), usually `/dev/ttyACM0`, 115200 8N1:

```bash
picocom -b 115200 /dev/ttyACM0
```

### VS Code

Open the folder and install the recommended extensions when prompted. `.vscode/` is set up for:

- **Build:** `Ctrl+Shift+B` runs `make`; errors land in the Problems panel. Flash, Size, Format and Lint are under *Terminal → Run Task*.
- **Debug:** `F5` builds, flashes and stops at `main` (Cortex-Debug + ST-LINK gdb server from CubeCLT). The *Peripherals* view shows live registers from `STM32G474.svd`. Close STM32CubeProgrammer first; only one tool can hold the ST-LINK.
- **Editing:** clangd for completion and clang-tidy warnings, Error Lens to show them inline, and Doxygen Documentation Generator (type `/**` + Enter above a function).

If you have Microsoft's C/C++ or Makefile Tools extensions installed, disable them for this workspace; they fight clangd.

## Layout

| Path | Contents |
| --- | --- |
| `src/` | Application and drivers (`clock`, `uart`, `syscalls`) |
| `linker/` | Linker script |
| `lib/cmsis-device-g4` | ST device headers, startup and `SystemInit` (submodule) |
| `lib/cmsis-core` | Arm CMSIS core headers (submodule) |
| `docs/` | Build tracker snapshot and the older 3D robot model |
| `docs/robot-car-cad/` | Current CAD of the car: STEP file, templates, parts list and build steps |

## Conventions

- Register access goes through the CMSIS names (`RCC->AHB2ENR`, `GPIO_MODER_MODE5_Pos`), with the reference manual section in a comment where the value isn't obvious.
- Every public function gets a Doxygen `@brief` in its header; preconditions go in `@pre`.
- clang-format owns whitespace. `.editorconfig` covers everything else.
- Reference docs: RM0440 (reference manual), UM2505 (Nucleo user manual), STM32G474RE datasheet.

# Code Style

We use `clang-format` with Google style (modified for 4 space indent).

## Naming Conventions

- **Classes**: `CamelCase` (e.g., `SortTracker`)
- **Functions**: `camelCase` (e.g., `detectObjects`)
- **Variables**: `snake_case` (e.g., `frame_count`)
- **Member Variables**: `snake_case` with trailing underscore (e.g., `max_age_`)
- **Constants**: `kCamelCase` or `ALL_CAPS` (e.g., `kMaxTracks`, `DEFAULT_FPS`)

## Structure
- Headers in `include/mot/`
- Source in `src/`
- `#pragma once` used in headers
- `namespace mot` for all code

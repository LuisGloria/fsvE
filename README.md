# fsvE - file system view EVOLVED
---

The old file system view is now almost impossible to build (at least on my exp), so I made one in C++ and raylib lol

---

### Running it:

The thing is already pre-built, so you can just download it and run the ./fsvE file.

### Building it:

```bash
mkdir build && cd build && cmake .. && make
```

There, that's it.
It *NEEDS* raylib installed!

---

# Commands:

---
```Usage: ./fsvE [options]

Options:
  --dir <path>               Directory to visualise (default: .)
  -arr, --allow-recursive-root
                             Recursive scan from / or a root-level dir.
                             WARNING: may freeze on large trees.
  -arh, --allow-recursive-home
                             Recursive scan of home / /home.
                             Same freeze warning applies here, careful.
  -IBM                       Render blocks as the old IBM machines:
                                   models/IBM1401.glb  small files
                                   models/IBM1311.glb  medium files
                                   models/IBM2314.glb  large files
                             Must be in ./models/ (falls back to cubes).
  -help, --help, -h          Show this lol.

Controls:
  W/A/S/D or Arrows          Pan camera
  Mouse wheel                Zoom
  RMB / MMB drag             Orbit
  Left-click                 Select block
  E                          Toggle edit mode (drag files between dirs)
  M                          Menu: [1/R] Rename  [2/D] Delete  [3/P] Props
  Esc                        Exit

Examples:
  ./fsvE --dir /home/user/foldername
  ./fsvE --dir / -arr
  ./fsvE --dir ~ -arh -IBM```

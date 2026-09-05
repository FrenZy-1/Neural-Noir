# Neural-Noir

A curses based text adventure game.

> [!WARNING]
> Initially made on windows with visual studio 2022. No plans to port to linux.

---

![FullscreenNotice](./public/images/1.webp)

![Logo](./public/images/3.webp)

![Gameplay](./public/images/7.webp)

---

### File Structure

```
NeuralNoir
├── CMakeLists.txt
├── LICENSE
├── main.cpp
├── public
│   └── images
│       ├── 1.webp
│       ├── 2.webp
│       ├── 3.webp
│       ├── 4.webp
│       ├── 5.webp
│       ├── 6.webp
│       └── 7.webp
├── README.md
└── src
    ├── core
    │   ├── app
    │   │   ├── data
    │   │   │   ├── DataManager.cpp
    │   │   │   └── DataManager.h
    │   │   ├── engine
    │   │   │   ├── node
    │   │   │   │   └── StoryNode.h
    │   │   │   ├── StoryEngine.cpp
    │   │   │   ├── StoryEngine.h
    │   │   │   └── utils
    │   │   │       └── StringUtils_Original.h
    │   │   ├── file-handler
    │   │   │   ├── FileHand_Original.cpp
    │   │   │   └── FileHand_Original.h
    │   │   ├── state
    │   │   │   └── GameState.h
    │   │   └── ui
    │   │       ├── char-types
    │   │       │   ├── FChar.cpp
    │   │       │   ├── FChar.h
    │   │       │   ├── PChar.cpp
    │   │       │   └── PChar.h
    │   │       ├── UIManager.cpp
    │   │       └── UIManager.h
    │   ├── conf
    │   │   ├── AppConfig.cpp
    │   │   └── AppConfig.h
    │   ├── story
    │   │   └── game.json
    │   └── utils
    │       ├── clock
    │       │   ├── Clock.cpp
    │       │   └── Clock.h
    │       ├── debug
    │       │   ├── DebugUtils.cpp
    │       │   └── DebugUtils.h
    │       ├── err-codes
    │       │   ├── ErrorCodes_Original.h
    │       │   └── ErrorHandler_Original.h
    │       ├── logs
    │       │   ├── Logger_Original.cpp
    │       │   ├── Logger_Original.h
    │       │   ├── LogGuard_Original.cpp
    │       │   └── LogGuard_Original.h
    │       └── path
    │           ├── Path_Original.cpp
    │           └── Path_Original.h
    ├── dependencies
    │   └── json.hpp
    └── misc
        └── RandomUtils.h

24 directories, 43 files
```

---

> Ik its bad 😭

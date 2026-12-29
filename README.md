# PromptDecor 0.1 — Windows source prototype

Target: Windows Geometry Dash 2.2091, Geode SDK 6.2.0. This repository contains the source code. Windows builds are available in Actions when the workflow passes. The standalone C++ planner and Python validation were tested; the native editor integration requires compilation and in-game testing. Use a COPY of a level first.

## Intended editor flow
Open a copied layout in the editor and click AI Deco. Enter an original theme, Generate, then Apply Plan. The model receives the prompt and aggregate layout statistics, not the full level or an API credential. It picks bounded style, density and hue values. Local code generates placements across layout blocks, slopes and hazards. The editor validates candidate object types as decoration, uses a single native paste operation, and limits output to 6,000 decorations. All generated objects are assigned editor layer 99. The existing gameplay geometry and level color channels are not edited. After generation the plan count is shown; this is not a visual preview. Undo behavior, color rendering, editor button position, and native paste position must be verified in-game.

Styles: neon, industrial, organic, minimal, cosmic. This is an early procedural decoration system, not a finished extreme-demon quality auto-builder. It uses a small set of existing decorative game objects and does not reproduce published levels, art, or music. No song synchronization, triggers, moving effects, custom backgrounds, or full AI-designed structures are implemented yet.

## Build with GitHub Actions
1. Open the PromptLevel repository's Actions tab. The workflow runs automatically on pushes to main. Do not upload an API key.
2. In the repository's Actions tab, run "Build Windows Geode Mod". The workflow uses the official Geode build action with the SDK version in mod.json.
3. If compilation succeeds, download its build artifact and extract the .geode file.
4. Place the compiled .geode in the game's geode/mods directory and restart Geometry Dash. Only install code you trust; test on a duplicate layout. If the build fails, share the compiler error so the bindings can be corrected.

Official build reference: https://github.com/geode-sdk/build-geode-mod
SDK setup: https://docs.geode-sdk.org/getting-started/sdk
A local Geode SDK and C++23 Windows toolchain can also build it, using CMake and GEODE_SDK.

## Run the AI bridge
Python 3, no third-party Python dependencies. The bridge listens only on 127.0.0.1:8765. It calls the OpenAI Responses API when an eligible, authorized API account is configured. API use may incur separate charges; use with a parent or guardian's approval and follow provider account requirements. The key must never be pasted into chat, source or a shared file. Set OPENAI_API_KEY in your local terminal environment using an approved account, and OPENAI_MODEL to a model available to that account. Then run:
    python bridge.py

The API setup guide is https://developers.openai.com/api/docs/quickstart
For a free local connectivity test, set PROMPTDECOR_TEST=1 and run python bridge.py. This intentionally returns a fixed theme without any AI request.

Example prompt:
    Dark neon cyan and purple technology, medium dense, glowing outlines, sparse air deco.
The bridge translates this into a theme; individual artistic instructions are approximate. Keep a copy of the original level.

## Verification
Run the platform-independent test: g++ -std=c++23 tests/planner_test.cpp -o planner_test && ./planner_test
Python syntax check: python -m py_compile bridge.py

Native SDK integration is uncompiled and no live API request has been made. If the user runs a different version, adjust mod.json and SDK using the official compatibility information; that alone does not guarantee compatibility.

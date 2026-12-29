# PromptDecor 0.2.0 for Windows
Geometry Dash 2.2091 and Geode 6.2.0. Download PromptLevel-Windows from the [latest passing build](https://github.com/irieredman41-pixel/PromptLevel/actions). Extract the ZIP and replace promptlevel.decorator.geode in geode/mods while the game is closed.

## Study references
1. Open a decorated level you own or have permission to edit. Choose AI Deco > Learn once per example. No Python is needed.
2. Repeat with similar levels. Each click contributes one equally weighted study, including repeats. Reset immediately clears all studies. Layer 99 is excluded to avoid studying the mod's output. The minimum is three occupied gameplay cells and eight decorations.
3. Open a copy of your own target layout. Local creates a fixed neon plan with the learned statistics, ignoring the prompt. Apply plan pastes the objects on layer 99. Check the results before saving.
4. For prompts, run the included bridge.py with Python 3 and click Generate. The updated bridge asks for separate styles for the three horizontal thirds. A previous bridge returning one theme also works.

The local profile averages decoration density, edge and floating placement, glow frequency, horizontal spacing, stacking, rear layer usage and scale for each third. Sparse thirds use the whole-level statistics. No reference coordinates, names or level files are saved or uploaded. There is no pretrained corpus or model fine-tuning. The planner groups adjacent blocks on a 30-unit grid, outlines exposed sides and generates layered details with a small set of validated objects. Slopes and scaled blocks are approximated as cells. It cannot reproduce complex artwork, moving effects or music sync. Test on a copy. In-game rendering, positioning and undo require verification.

## Bridge
The AI path sends the target layout counts, span and prompt to the OpenAI Responses API through localhost port 8765. Use an eligible authorized account with guardian approval. API charges are separate. Keep OPENAI_API_KEY private and set OPENAI_MODEL to a model available to that account. In the extracted folder run `python bridge.py`. For a fixed test set `$env:PROMPTDECOR_TEST = "1"` in PowerShell first. Close any older bridge before starting a new one.

## Tests
Run `g++ -std=c++23 tests/planner_test.cpp -o planner_test && ./planner_test`. Tests use synthetic layout and decoration samples.

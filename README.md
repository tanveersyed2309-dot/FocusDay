FocusDay: Distraction-Free Day Planner

Phones, social media, games and streaming take hours from our day. FocusDay builds a full
hour-by-hour plan from your tasks and distractions, and helps you recover when you slip.

 Features
- Day plan from wake-up to sleep, with yoga, meditation and sports
- Hardest task placed in the morning, when the mind is fresh
- Plan changes with your distractions (for example "one tab only")
- Protected, time-limited fun slot, so fun is planned instead of banned
- Rescue mode: pick what distracted you, get a tip, start a focus sprint
- Report: focused minutes, times distracted, biggest enemy

 How it works
The planning logic is written in C (`planner.c`) and compiled to WebAssembly.
`index.html` contains the compiled engine and a small HTML/JS layer for the screen.

 Run it
Open `index.html` in any browser. No installation needed.

 Rebuild the C engine
zig cc -target wasm32-freestanding -nostdlib -O2 -Wl,--no-entry -o planner.wasm planner.c

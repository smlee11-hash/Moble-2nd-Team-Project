# Final 2026-10-22 host smoke test

`smoke.cpp` verifies the finalized handoff settings, two conveyor transfer schedules and STOP using stubbed Arduino hardware.

Linux/WSL example from project root:

```sh
g++ -std=c++17 -O0 -I tests/bench/main_sorting/stubs tests/final_handoff/smoke.cpp -o /tmp/conveyor_handoff_smoke
/tmp/conveyor_handoff_smoke
```

Windows with MSVC x64 Native Tools Command Prompt:

```bat
cl /nologo /std:c++17 /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS /I tests\bench\main_sorting\stubs /Fe:"%TEMP%\conveyor_handoff_smoke.exe" tests\final_handoff\smoke.cpp
"%TEMP%\conveyor_handoff_smoke.exe"
```

The smoke test reuses helper functions from the historic integration test; it does not execute that old test's outdated expectations. It does not access real hardware or validate mechanical motion.

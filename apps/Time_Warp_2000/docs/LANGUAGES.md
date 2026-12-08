# Language support

This is a native reimplementation, not the complete v1.1 runtime. Current supported syntax:

- BASIC: optional line numbers (executed in file order), REM, LET and implicit assignment, PRINT, INPUT, IF/THEN, GOTO, GOSUB, RETURN, FOR/NEXT/STEP, END/STOP. Numeric and string variables, arithmetic, comparisons, INT, ABS, RND, LEN. PRINT joins fields with spaces. No arrays, file I/O, graphics or compiler yet.
- PILOT: T:, A:, U:, C: (assignment), L:, J:, J(condition):, Y:, N:, MT:, M:, R: (comment), END and E:. *NAME* interpolation and expressions. The source v1.1 implements both Y: and N: as truth tests; this preview preserves that behavior. Some original sample programs use other syntax not implemented by the original engine. No general runtime commands or external access.
- Logo: FD/FORWARD, BK/BACK/BACKWARD, RT/RIGHT, LT/LEFT, PU/PENUP, PD/PENDOWN, CS/CLEARSCREEN, HOME, SETXY, REPEAT with nested brackets, HEADING, POSITION, SETCOLOR/COLOR/SETCOLOUR (black, red, green, blue). Heading zero points right as in the recovered interpreter. Semicolon comments. No procedures, variables, macros or advanced drawing yet.

Unknown commands and malformed expressions are errors. Programs start with fresh state. There is an instruction limit and a 256 KiB source limit. The GUI renders the final drawing after execution, not live. The first editor is single-document; tabs and syntax coloring are planned.

The historical source is preserved separately on Neptune. The original MIT license is retained.

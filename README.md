# Smart Attendance & Resource Management System

A C++17 console application for the ITE 001 ETEEAP assessment. It lets a faculty operator log student attendance and manage shared classroom resources.

## Requirements

- macOS with Xcode Command Line Tools installed
- A C++17 compiler (`clang++`)
- Visual Studio Code with the Microsoft C/C++ extension is recommended for editing and debugging

Install the compiler, if needed:

```bash
xcode-select --install
```

## Build and Run

From this project folder, compile the program. The following command explicitly
uses the full Xcode toolchain, which is the reliable choice on Mac:

```bash
DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer xcrun clang++ \
  -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
  src/main.cpp src/console.cpp src/prompts.cpp src/domain.cpp \
  -o smart-attendance
```

Run it:

```bash
./smart-attendance
```

The program stores data only while it is running. Closing it starts a new session with the original roster and resource availability.

Each menu screen includes a session summary. It shows the number of students
present and the number of resources available or in use, so the faculty
operator can immediately see the result of each action.

When run in an interactive terminal, the interface uses color, clean screen
transitions, labeled feedback, and a short pause after each action. Numbered
choices keep navigation portable and easy to demonstrate. When input or output
is redirected, colors, clearing, and pauses are automatically disabled so
scripts remain deterministic and readable.

## Test the Core Rules

```bash
DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer xcrun clang++ \
  -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
  tests/test_smart_attendance.cpp src/domain.cpp -o smart-attendance-tests
./smart-attendance-tests
```

The test program is intentionally silent when every assertion succeeds.

Test the reusable prompt behavior:

```bash
DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer xcrun clang++ \
  -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
  tests/test_prompts.cpp src/prompts.cpp -o smart-attendance-prompt-tests
./smart-attendance-prompt-tests
```

Test the complete console workflow with redirected input and output:

```bash
DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer xcrun clang++ \
  -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
  tests/test_console.cpp src/console.cpp src/prompts.cpp src/domain.cpp \
  -o smart-attendance-console-tests
./smart-attendance-console-tests
```

All three test programs are intentionally silent when their assertions pass.

## Project Structure

The project separates the reusable business rules from the terminal interface:

- `include/smart_attendance/domain.hpp` declares the student/resource data and
  attendance/resource rules.
- `src/domain.cpp` implements those rules without reading from or writing to
  the console.
- `include/smart_attendance/prompts.hpp` and `src/prompts.cpp` provide reusable
  selections, text input, confirmations, panels, messages, terminal styling,
  and redirected-mode behavior.
- `src/console.cpp` composes the attendance and resource screens from those
  prompt primitives.
- `src/main.cpp` starts the application by combining the initial data and
  console workflow.
- `tests/test_smart_attendance.cpp` tests the domain rules directly,
  `tests/test_prompts.cpp` tests generic prompt behavior, and
  `tests/test_console.cpp` tests a complete scripted application session.

## Sequence

1. Start the program and show the session summary with zero students present
   and three resources available.
2. Manage resource `R-001`, then enter `2026-002` before logging attendance.
   Show that the program requires attendance first and keeps the resource Available.
3. Select **Log Student Attendance** and enter `2026-001`. Show the updated
   summary.
4. Log `2026-001` again to show duplicate protection.
5. Enter an invalid ID such as `9999` to show validation.
6. Log attendance for `2026-002`, then view the attendance list.
7. Manage resources, choose `R-001` from the numbered list, then enter
   `2026-002` to check it out. Show the updated summary.
8. Choose `R-001` again and return it with `Y`.
9. Choose `R-002`, enter `9999`, and show the unauthorized-use alert.
10. Select Exit and confirm with `Y`.

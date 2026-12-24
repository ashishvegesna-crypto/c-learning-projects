# C Learning Projects

Small projects I use to learn C. I'm a first-year B.Tech CSE student at SRM University-AP.

## Game of Life

![R-pentomino after 500 generations, with the population graph below](game-of-life/screenshot.png)

Conway's Game of Life in the terminal, in [`game-of-life/life.c`](game-of-life/life.c). The world is 80 x 44 cells, and each character on screen shows two cells using the half block symbol `▀`.

### Features

- 12 starting choices: random soup, glider, pulsar, Gosper glider gun (with an "eater" that swallows its gliders), R-pentomino, lightweight spaceship, acorn, diehard, pentadecathlon, pi-heptomino, a world loaded from a text file (choice 11) and an oscillator garden of a blinker, toad, beacon and block (choice 12).
- Random soup: choose how crowded it is (1 to 100 percent of cells alive) and give a seed number. The same seed always makes the same soup (0 means a new soup every time, and the seed used is always shown so you can type it in later).
- Joined edges: a glider that leaves on one side comes back on the other.
- Loop detection: when the world settles into a loop (an oscillator such as the pulsar, with a period of 2 to 30 generations), the program tells you the period and how many cells are alive during the loop. You can ask it to stop there (the default is to keep running).
- A short summary of your settings (pattern, generations, delay, edges and the rough run time) before the animation starts.
- Cells change colour smoothly as they get older: pale yellow (just born), green, sky blue, then indigo. A cell that dies leaves a purple glow that fades away.
- Results at the end: peak population and when it happened, average and lowest population, total births and deaths, the age of the oldest cell still alive, and a small graph of the population over time.
- Save the final world to a text file and load it again later (see below).
- Play again without restarting the program (answer 1; Enter means no).
- Press Enter at each question to use the default. Press Ctrl+C during the animation to stop early and still see the results (at a question, Ctrl+C ends the program as usual).

### Build and run

```
cd game-of-life
gcc -std=c17 -Wall -Wextra life.c -o life
./life          # Windows PowerShell: .\life.exe
```

What it uses: 2D arrays, structs for colours, double buffering (`grid` and `next`), arrays of strings for patterns, `#define` / `#ifdef` for Windows and Linux, ANSI escape codes for the animation, and `fgets` + `strtol` for safe input.

### Saving and loading a world

At the end of a run, the program asks `Save the final world to a file?`. Type a file name such as `mine.txt` and press Enter (or just press Enter to skip). The file is plain text, one line per row of the world, with `O` for a live cell and `.` for a dead cell:

```
# Life in the terminal: world of 80 x 44 cells
# O = alive, . = dead
.O..
..O.
OOO.
```

To start from a saved world, pick choice 11 (`From a file`) and type the file name. Press Enter instead to use the glider gun. You can also write a world by hand in any text editor:

- A line that starts with `#` is a comment, and empty lines are ignored.
- A world can be up to 80 characters wide and 44 rows tall. A smaller world is placed in the middle of the screen.
- Only `O` and `.` are allowed in a row.
- If the file is missing, empty, too big, or has other characters, the program says what is wrong and asks for another file.

Try [`example_world.txt`](game-of-life/example_world.txt): two gliders that crash, a blinker and a block. Run `./life`, choose 11 and type `example_world.txt` (start the program from inside the `game-of-life` folder).

If you see codes like `←[48;2;` instead of coloured squares on an old Windows console, set `USE_COLOR` to `0` at the top of `life.c`.

### Testing the rules

[`test_life.c`](game-of-life/test_life.c) checks the 3 rules on a block (never changes), a blinker (flips every generation), a glider (moves 1 down and 1 right every 4 generations), a lonely cell and a blinker across joined edges. It does not copy the game: it `#include`s `life.c` (renaming its `main`), so it tests the real `step()`.

```
cd game-of-life
gcc -std=c17 -Wall -Wextra test_life.c -o test_life
./test_life     # Windows PowerShell: .\test_life.exe
```

It ends with `12 checks, 0 failed.` when all is well.

## Library

A small library in the terminal, in [`library/library.c`](library/library.c). It starts with a few books, and each book gets a number that never changes, so you can borrow and return it by that number.

### Features

- List the books in a table with their number, title, author and year, in order of number, title, author or year (capitals are ignored, and Enter means by number).
- Add a book (up to 50). Spaces around the title and author are removed, and an empty answer is asked again.
- Search for part of a title or an author's name, ignoring capitals (`c prog` finds The C Programming Language).
- Borrow a book by its number with your name, and return it. The list shows who has each book, and a book that is already borrowed (or already on the shelf) is refused.
- One reader can have up to 3 books at once (names are matched ignoring capitals, so `asha` and `Asha` are the same reader). Choice 7 shows the books a reader has.
- Edit a book (choice 8) to fix its title, author or year. The old value is shown, and Enter keeps it.
- A summary (choice 9): how many books there are and how much room is left, how many are on the shelf or borrowed, the oldest and newest book, and each reader with the number of books they have.
- Remove a book after typing 1 to confirm (Enter means no). A borrowed book must be returned first. The other books keep their numbers, and a removed number is never given to a new book.
- The books are saved in `library.txt` after every change and read back when the program starts, so nothing is lost when you quit (see below).

### Build and run

```
cd library
gcc -std=c17 -Wall -Wextra library.c -o library
./library       # Windows PowerShell: .\library.exe
```

What it uses: an array of structs inside another struct, a pointer to the library passed to each function, `qsort` on an array of pointers to the books (so the books themselves never move) with the compare function chosen through a function pointer, `snprintf` to copy text safely, `%-34.34s` to keep the table columns in line, `memmove` to remove spaces, a search that compares letters with `tolower`, and `fprintf` / `fgets` to write and read a text file.

### The library file

`library.txt` is made in the folder you run the program from. The first time there is no file, so the program starts with 4 books and saves them. Each book is one line, with the fields split by `|` (so `|` cannot be typed in a title or name):

```
# Library: number|year|title|author|borrower (empty if on the shelf)
next|5
1|1978|The C Programming Language|Kernighan and Ritchie|
2|1991|Let Us C|Yashavant Kanetkar|Asha
```

You can edit it in a text editor. Lines starting with `#` and empty lines are ignored. A line with a missing field, a bad number or year, text that is too long, or a book number used twice is skipped, and the program says which line it was. The `next|5` line keeps the number for the next new book. If it is missing, new books get the number after the highest one in the file.

### Testing

[`test_library.c`](library/test_library.c) checks the parts that do not need the keyboard: trimming and comparing text, the search, book numbers (a removed number is never given again, and a full library refuses a book), the 3-book limit per reader, counting each reader once in the summary, sorting by number, title and year, reading a line of the file (good lines and 6 kinds of bad ones), and saving and loading, including a file with Windows line ends. Like `test_life.c`, it `#include`s `library.c`, and it uses its own file `test_library.txt`, so your `library.txt` is never changed.

```
cd library
gcc -std=c17 -Wall -Wextra test_library.c -o test_library
./test_library  # Windows PowerShell: .\test_library.exe
```

It ends with `51 checks, 0 failed.` when all is well.

## Maze

A maze in the terminal, in [`maze/maze.c`](maze/maze.c). It makes a random maze or reads one from a text file, draws it and finds the shortest way from the start to the end.

### Features

- Make a random maze (choice 1, the default) of any odd size from 5 x 5 to 41 x 79 (Enter means 21 rows and 41 columns). The start is at the top left and the end at the bottom right, and there is exactly one way between any two squares (unless you ask for extra openings).
- Ask for extra openings (0 to 30 percent, Enter means none) to knock down some of the walls left between rooms, so the maze has loops and more than one way from `S` to `E`. The program says how many walls were knocked down.
- Give a seed number to get the same maze again (Enter means a new maze each time, and the seed used is always shown).
- Save a random maze to a text file at the end (Enter skips), and read it back later.
- Read a maze from a text file (choice 2) and draw it, with its size, the number of open squares and where the start and the end are. Give the file name when starting the program (`./maze my_maze.txt`), or type it when asked (Enter means `example_maze.txt`).
- Walk through the maze yourself first (answer 1, Enter means no). You are the `@`, and you move with `w` (up), `a` (left), `s` (down) and `d` (right), several at once such as `ddds`. A wall stops you in front of it. At the end the program says whether you found the shortest way or how many steps more you took. Type `q` to give up and see the way out.
- Find the shortest way from `S` to `E` and draw it with dots, with the number of steps and how many squares the search looked at, or say that there is no way through.
- Walk the maze with your right hand on the wall, the way a person might, and compare its number of steps with the shortest way, or say that the walk goes round in a circle and never reaches `E`.

### Build and run

```
cd maze
gcc -std=c17 -Wall -Wextra maze.c -o maze
./maze          # Windows PowerShell: .\maze.exe
```

What it uses: a 2D array of `char` inside a `struct` (copied whole to draw the `@` on a spare maze), an `enum` for what happened on a walk, `fgets` to read the file line by line, `snprintf` to build an error message that says exactly what is wrong, and a queue built on an array for the search, recursion and `rand` / `srand` to make a maze, and `fprintf` to save it.

### How a random maze is made

The squares at odd rows and odd columns are rooms, and every square between them starts as a wall. From a room, the program picks a direction at random. If the room two squares that way has not been visited yet, it knocks down the wall in between and carries on from that room with a recursive call. When a room has no unvisited rooms next to it, the call returns, so the program goes back to the room before and tries its other directions. This is called recursive backtracking. Every room is reached once and no wall is knocked down into a room that is already open, so the maze has no loops.

Extra openings are added after that. The program looks at every wall that still stands between two rooms (on a room row between a room on the left and right, or on a room column between a room above and below) and knocks it down with the chance you chose. The squares where wall rows and wall columns cross are never opened, so the maze still looks like a maze, and with 0 percent no random numbers are used for them, so a seed gives the same maze whether or not the question is answered.

### How the shortest way is found

The program uses a breadth-first search. It starts at `S` and first visits every square 1 step away, then every square 2 steps away, and so on, like water spreading out. A queue (first in, first out) keeps the squares in that order. So the first time the search reaches `E`, it has come the shortest way. Each square remembers the square it was reached from, and the program follows those back from `E` to `S` to put the dots on the path.

### Keeping your right hand on the wall

The walk starts at `S` facing up. At every square it turns right if it can, otherwise goes straight on, otherwise turns left, and turns back only at a dead end. In a maze with no loops all the walls are joined into one piece, so this always gets out, but it walks into every dead end on the way and is usually much longer than the shortest way. With loops, some walls can be an island that is not joined to the rest. If `E` is only beside walls the walk does not follow, it goes round and round forever. The walk has no choices to make, so the program remembers each square and the way it was facing, and stops as soon as the walk is back on the same square facing the same way. The breadth-first search does not have this problem, because it does not follow walls at all.

### The maze file

Each line of the file is one row of the maze:

```
#########
#S    # #
### # # #
#   #   #
# ##### #
#      E#
#########
```

- `#` is a wall, a space is an open square, `S` is the start and `E` is the end. There must be exactly one `S` and one `E`.
- A maze can be up to 79 characters wide and 41 rows tall. Empty lines are skipped.
- A row that is shorter than the others is filled with walls on the right, so it does not matter if a text editor removes spaces at the end of a line.
- If the file is missing, empty, too big, or has other characters, the program says which line is wrong.

Try [`example_maze.txt`](maze/example_maze.txt) (start the program from inside the `maze` folder).

### Testing

[`test_maze.c`](maze/test_maze.c) checks reading maze files (a good file, Windows line ends, a short row, and 6 kinds of bad files), the shortest way (including a maze with a short way and a long way round, a maze with no way through, and a way along the very edge), the right hand walk (a long way round, a maze where it goes in a circle round one island while `E` is beside another, and 20 random mazes where it always gets out), walking with `w`, `a`, `s` and `d` (capitals and spaces, stopping at a wall, at the edge, at a letter that is not a move and at `E`), 100 random mazes of 5 sizes (every room open, a wall all the way round, no loops and the end always reachable), that the same seed makes the same maze, extra openings (each opens one square, the outside wall and the crossing squares stay closed, and the shortest way never gets longer), and that a saved maze loads back the same. Like the other tests, it `#include`s `maze.c`, and it uses its own file `test_maze.txt`.

```
cd maze
gcc -std=c17 -Wall -Wextra test_maze.c -o test_maze
./test_maze     # Windows PowerShell: .\test_maze.exe
```

It ends with `646 checks, 0 failed.` when all is well.

## Quiz

A multiple choice quiz about C in the terminal, in [`quiz/quiz.c`](quiz/quiz.c).

### Features

- 8 built-in questions with 4 answers each. Type `a`, `b`, `c` or `d` (capitals are fine); anything else is asked again.
- After each answer the program says whether it was right, and shows the right answer if it was not.
- Read the questions from a text file instead (`./quiz questions.txt`). A bad line is skipped and the program says which line and what is wrong; a missing or empty file is reported and the program stops.
- Choose how many questions to ask (Enter means all of them). The questions are put in a random order and the 4 answers of each are shuffled too, so `a` is not always right.
- Give a seed number to get the same order again (Enter means a new order each time, and the seed used is always shown).
- At the end it shows the score and a mark out of 10, then lists each question that was missed with its right answer.
- Best results: type a name (Enter skips) and the result goes into a table of the best 5, saved in `quiz_scores.txt` and shown with a `<- you` mark. A result is better with a higher share of right answers, or with more questions asked when the share is the same, and an equal older result keeps its place.

### Build and run

```
cd quiz
gcc -std=c17 -Wall -Wextra quiz.c -o quiz
./quiz          # Windows PowerShell: .\quiz.exe
```

What it uses: a `struct` with an array of answer strings, a `static const` array of structs, `fgets` for safe input, `'a' + i` to turn a number into a letter and back, `fopen` / `fgets` with `strchr` to split each line of the question file at its `|` signs, and `rand` / `srand` with a Fisher-Yates shuffle (going from the end, each place swaps with a random place at or before it), where swapping two answers also moves the number of the right one.

### The question file

Each line is one question, with the question, the 4 answers and the letter of the right answer split by `|` (so `|` cannot be used inside a question). Lines starting with `#` and empty lines are ignored, and spaces round each part are removed:

```
What does the % operator give for 17 % 5?|3|2|3.4|0|b
```

A question or an answer can be up to 119 characters, and up to 50 questions are used. Try [`questions.txt`](quiz/questions.txt) with `./quiz questions.txt` (start the program from inside the `quiz` folder).

### The score file

`quiz_scores.txt` is made in the folder you run the program from, one result per line as `name|right|asked` (so a `|` typed in a name becomes `-`, and a name is cut at 20 characters). A line with a missing field, a bad number or more right answers than questions is skipped.

### Testing

[`test_quiz.c`](quiz/test_quiz.c) checks reading one line of the question file (a good line, spaces, a capital letter and a Windows line end, and 8 kinds of bad lines including answers that are too long), loading a file (missing, empty, comments and empty lines, a last line with no line end, the limit on questions, and that `questions.txt` itself loads), the built-in questions, the shuffles (the right answer is still marked after 200 shuffles, every question is kept exactly once, the same seed gives the same order, every question can come first) that `random_below` stays in range and is fair, and the best results table (which result is better, the order, the limit of 5, saving and loading, and bad lines in the file). Like the other tests, it `#include`s `quiz.c`, and it uses its own files `test_quiz.txt` and `test_quiz_scores.txt`.

```
cd quiz
gcc -std=c17 -Wall -Wextra test_quiz.c -o test_quiz
./test_quiz     # Windows PowerShell: .\test_quiz.exe
```

It ends with `43 checks, 0 failed.` when all is well.

## Adventure

A small text adventure in the terminal, in [`adventure/adventure.c`](adventure/adventure.c). It is the morning of your first C exam, and you start in your hostel room at 8:30. Get into the exam hall with your hall ticket, your ID card and a pen before the exam starts at 9:00.

### Features

- 7 places in the college to walk between: your hostel room, the corridor, the canteen, the library, the computer lab, the staircase and the exam hall.
- Move with `go north` or just `north` or `n` (and the same for east, south and west). The first time you enter a place you get its full description and its exits; after that only its name, and `look` (or `l`) describes it again.
- 5 things to find: `take` (or `get`) and `drop` them by their name or its last word (`take lab key`, `take key` and `take the key` are the same), `examine` (or `x`) one to read about it, and `inventory` (or `i`) shows what you carry. The place's description lists what is lying there.
- You can carry only 3 things, so something has to be put down on the way.
- The computer lab is locked. Going through its door with the lab key unlocks it, and it stays open after that.
- The invigilator lets you into the exam hall only with the hall ticket, the ID card and the pen, and says which of them you are missing.
- A clock in the prompt (`[8:42] >`) goes on by one minute for every move, take and drop (looking around is free). You are warned at 8:50, and at 9:00 the exam starts without you. If you make it, the game says how many minutes you had to spare.
- `save` keeps the game in `adventure_save.txt` (or the file you name, such as `save before_lab.txt`) and `load` brings it back, at no cost in minutes (see below).
- `help` (or `?`) lists the commands and `quit` (or `q`) stops. Capitals and extra spaces do not matter, and a word the game does not know is named in the answer.
- At the end it says how many times you moved and how many of the places you saw.

### Build and run

```
cd adventure
gcc -std=c17 -Wall -Wextra adventure.c -o adventure
./adventure     # Windows PowerShell: .\adventure.exe
```

What it uses: an `enum` for the 4 directions (with `DIRECTIONS` at the end as the count), an array of `struct`s for the rooms set up with designated initialisers (`[LIBRARY] = {...}`), where each room's `exit[4]` holds the number of the room that way or `NO_EXIT`, so a move is `room = ROOM[room].exit[direction]`, a second `enum` for the commands, an array of item structs where `item_at[item]` is the room each one is in or `CARRIED`, a third `enum` for whether the game is still going, won or lost, the time kept as minutes after midnight and printed with `%d:%02d`, and a parser that splits a line into its first word and the rest in small letters with `isspace` and `tolower` (keeping a copy of the rest with its capitals for file names), and `fprintf` / `fgets` with `strtol` to save and load a game.

### The saved game

The file is made in the folder you run the program from. It is plain text with one value on each line:

```
# Adventure: a saved game
room 2
clock 514
moves 2
lab_open 0
visited 1110000
items -2 -2 4 5 2
```

The rooms are numbered from 0 (your hostel room, the corridor, the canteen, the staircase, the library, the computer lab and the exam hall), and `clock` is the time in minutes after midnight (514 is 8:34). `visited` has a 0 or 1 for each room, and `items` gives the room of the ID card, lab key, pen, hall ticket and coffee, with -2 for a thing you carry. Lines starting with `#` and empty lines are ignored, and Windows line ends are fine. The whole file is read into a spare game first. If a line is missing, has a wrong value (such as a time after 8:59, more than 3 things carried or a game already in the exam hall) or is not part of a saved game, the program says which line is wrong and the game goes on as it was.

### Testing

[`test_adventure.c`](adventure/test_adventure.c) checks reading commands (capitals and extra spaces, one-letter directions, `the` in front of a name, a file name that keeps its capitals, and words too long to fit), that every exit on the map leads back the opposite way, moving and the clock (a wall or looking around costs no minute, and 30 minutes of walking is too late), taking and dropping (the limit of 3 and things that are not there), the locked lab and that it stays open, the invigilator's check, the shortest win (14 minutes) and going in at 8:59, and saving and loading (the same game comes back, Windows line ends, and 12 kinds of bad files that are refused while the game stays as it was). It plays whole games through the same `do_command()` the program uses for each typed line. The game's own printing goes to `test_adventure_out.txt` so only the results are shown, and it uses its own save file `test_adventure_save.txt`. Like the other tests, it `#include`s `adventure.c`.

```
cd adventure
gcc -std=c17 -Wall -Wextra test_adventure.c -o test_adventure
./test_adventure   # Windows PowerShell: .\test_adventure.exe
```

It ends with `79 checks, 0 failed.` when all is well.

## Spreadsheet

A small spreadsheet in the terminal, in [`spreadsheet/spreadsheet.c`](spreadsheet/spreadsheet.c). The sheet has 8 columns (A to H) and 20 rows, like the top left corner of Excel.

### Features

- Type a cell's name and what goes in it: `B1 8500` puts in a number and `A1 Rent` a label. A label that looks like a number starts with `'` (`A2 '2026`), and the `'` is not shown.
- Numbers can be whole, decimal or written like `1e6`. A number too big for a `double` (such as `1e999`) is refused.
- Formulas start with `=` and use numbers, cells, `+ - * /`, a minus sign in front and `( )`: `C1 =B1*12` or `C3 =(C1+C2)/2`. Every formula is worked out again after each change, so changing `B1` changes `C1` too. An empty cell counts as 0.
- 5 functions for a range of cells such as `B1:B8` (or a block such as `A1:C4`): `SUM`, `AVG` (or `AVERAGE`), `MIN`, `MAX` and `COUNT`, as in `B9 =SUM(B1:B8)`. They also take single values and several things split by commas, such as `=MAX(B1:B8, 100)` or `=AVG(B1, B3, C1:C4)`, and can be used inside a bigger formula (`=SUM(B1:B3)*12`). Empty cells and labels in a range are skipped, so `COUNT` gives how many numbers there are, and `AVG` of no numbers is `#DIV/0`.
- A formula that is written wrongly is refused, with a `^` under the place where it goes wrong and what was expected there (such as `expected )`).
- A formula that cannot be worked out shows an error in its cell: `#DIV/0` for a division by zero, `#VALUE` when it uses a label, `#CYCLE` when it needs its own answer (such as `A1 =B1` and `B1 =A1`) and `#NUM` when the answer is too big. A formula that uses one of these cells shows the same error.
- The sheet is printed after every change, down to the last row in use (at least 5 rows). Numbers stand on the right of their column with up to 2 decimals (`2.50` is shown as `2.5`), a big number is shown as `1.23e+08` so it fits in 8 characters, and a long label is cut to 8 characters.
- `copy D2 D3:D9` copies a cell into a block, as filling down does in Excel. The cells in a copied formula move along with it: `D2 =B2*C2` copied one row down becomes `=B3*C3`. A `$` keeps a column or a row fixed, so `E2 =D2*$H$1` copied down becomes `=D3*$H$1` and every row uses the tax rate in `H1`. A copy that would move a cell off the sheet (or make a formula longer than 60 characters) is refused and nothing is changed.
- `save` keeps the sheet in `spreadsheet.txt` and `load` brings it back; both take another file name too (`save budget.txt`). Name a file when the program starts to begin with it (`./spreadsheet example_budget.txt`); if it does not exist yet, the sheet starts empty and `save` makes it. Without a name, `save` and `load` use the last file loaded or saved.
- On `quit` with changes that are not saved, it asks whether to save them first (Enter means no).
- Type a cell's name alone (`B1`) to see everything in it (for a formula, the formula and its answer, or what its error means), `clear B1` to empty it and `show` to print the sheet again.
- `help` (or `?`) lists the commands and `quit` (or `q`) stops. Capitals do not matter, and a cell outside the sheet (such as `I1` or `A21`) is named in the answer.

### Build and run

```
cd spreadsheet
gcc -std=c17 -Wall -Wextra spreadsheet.c -o spreadsheet
./spreadsheet   # Windows PowerShell: .\spreadsheet.exe
```

What it uses: `argc` / `argv` for the file to start with, a 2D array of structs (`sheet->cell[row][col]`) where each cell keeps exactly what was typed and an `enum` says whether it is empty, a number or a label, turning `B7` into `col = 'B' - 'A'` and `row = 7 - 1` (and back with `'A' + col`), `strspn` and `strtod` with `isfinite` to tell a number from text, `printf` widths (`%*s` on the right, `%-*.*s` on the left and cut) to line up the columns, a recursive descent parser for the formulas (see below), and `fprintf` / `fgets` to save and load the sheet.

### How a formula is worked out

The parser has one function for each level of the grammar. `expression()` reads terms joined by `+` and `-`, `term()` reads factors joined by `*` and `/`, and `factor()` reads a number, a cell, a function with its `( )`, a minus sign followed by another factor, or a whole expression in `( )` by calling `expression()` again. Because `*` and `/` are read one level lower down, `=2+3*4` gives 14 and `=(2+3)*4` gives 20. A name of two letters or more is a function and a letter with digits is a cell. Each thing given to a function is first tried as a range (a cell, `:` and a cell), and if it is not one, the parser goes back and reads it as an expression, so `SUM(B1:B3, B4*2)` and even `SUM(SUM(A1:A3), 5)` work. A `Totals` struct collects the sum, the count, the smallest and the largest number, and the function picks what it needs from it. The same parser checks a new formula without the sheet (every cell counts as 0) to find mistakes before the formula is kept.

When a formula uses a cell with another formula in it, that formula is worked out first, so the functions call each other through `cell_value()`. Each formula is marked `NOT_DONE`, `WORKING` or `DONE`. Coming back to a formula that is still `WORKING` means the cells go round in a circle, and that is a `#CYCLE` instead of a crash. A formula that is `DONE` is not worked out again, so even a long chain of formulas takes only one pass.

### The sheet file

The file is made in the folder you run the program from. It has one line for each cell that is not empty, written just as it would be typed, so a file can also be written by hand:

```
# Spreadsheet: one cell on each line, as it would be typed
A2 Hostel
B2 6000
C2 6000
D2 =B2-C2
B9 =SUM(B2:B7)
```

Lines starting with `#` and empty lines are skipped, spaces round a line do not matter, and Windows line ends are fine. Loading types every line into a spare sheet first. If a line does not start with a cell, is too long, or holds something the sheet would refuse (such as a wrongly written formula, shown with its `^`), the program says which line it is and the sheet stays as it was. Try [`example_budget.txt`](spreadsheet/example_budget.txt), a month of college money with what is left of each budget, each item's share of the spending in percent (`=C2/$C$9*100`), the totals and the averages: `./spreadsheet example_budget.txt` (start the program from inside the `spreadsheet` folder).

### How copying moves the cells

`move_formula()` walks through the formula's text and copies it character by character. Where a cell starts (`$` or a letter that is not inside a word such as `MAX`), it reads the cell, adds the number of rows and columns between the old place and the new one, except for a part after a `$`, and writes the new name instead. A copy into a block is done in two passes: the first only checks that every copy works, and the second puts them in, so a refused copy never leaves the sheet half changed.

### Testing

[`test_spreadsheet.c`](spreadsheet/test_spreadsheet.c) checks cell names (`h20`, and 11 kinds of names that are not cells, and `$` in a formula), telling numbers from labels (`inf`, `0x1A` and `1e999`), how numbers are shown in 8 characters, formulas (the order of `+` and `*`, minus signs, spaces, cells further down and working everything out again after a change), the 4 errors and how they spread and go away (including a circle of 3 cells), 20 formulas that are written wrongly and where the `^` points, the 5 functions (ranges written either way, blocks, labels that are skipped, a function inside a function and functions of no numbers), copying (moving cells, `$`, function names, cells that would leave the sheet, a copy that gets too long and a copy that is refused as a whole), and saving and loading (the same sheet comes back, Windows line ends and comments, 8 kinds of bad files that are refused while the sheet stays as it was, a missing file, and that `example_budget.txt` loads with the right totals). Like the other tests, it `#include`s `spreadsheet.c`, and it uses its own file `test_spreadsheet.txt`.

```
cd spreadsheet
gcc -std=c17 -Wall -Wextra test_spreadsheet.c -o test_spreadsheet
./test_spreadsheet   # Windows PowerShell: .\test_spreadsheet.exe
```

It ends with `122 checks, 0 failed.` when all is well.

## Practice

Small daily C programs, one idea at a time, in [`practice`](practice/). Each one is a single file with no extra libraries. Build and run any of them like this (the program name is the file name without `.c`):

```
cd practice
gcc -std=c17 -Wall -Wextra day05_stack.c -o day05_stack
./day05_stack   # Windows PowerShell: .\day05_stack.exe
```

### Getting started: printing and basic input

- `day01.c`: printing text with `printf`
- `day02.c`: star triangle with nested `for` loops
- `day06_patterns.c`: diamond, hollow square, Floyd's triangle and number pyramid with nested `for` loops and a `switch` menu

### Numbers and maths

- `day03_calculator.c`: add, subtract, multiply and divide, with a check for division by zero
- `day03_leap_year.c`: check whether a year is a leap year using `%`, `&&` and `||`
- `day03_multiplication_table.c`: multiplication table for a chosen number with a `for` loop
- `day03_largest_of_three.c`: find the largest of three numbers with a helper function
- `day03_prime_checker.c`: check whether a number is prime, using `break` and `%`
- `day03_factorial.c`: factorial of 0 to 20 with a `for` loop, and why 20 is the limit
- `day03_palindrome.c`: check whether a number is a palindrome by reversing its digits with a `while` loop
- `day03_fibonacci.c`: the first Fibonacci numbers and their sum, and why 92 terms is the limit for `unsigned long long`
- `day04_primes.c`: list all primes up to a limit (up to 100000) with the Sieve of Eratosthenes, using an array of flags
- `day04_gcd_lcm.c`: greatest common divisor with Euclid's algorithm (every step shown) and the least common multiple, using `long long`
- `day12_fractions.c`: a calculator for exact fractions such as `1/6 + 3/10`, `2 1/2 / 0.25` or `6/-8`, kept in a `struct` of two `long long`s in their simplest form (both parts divided by their greatest common divisor, with the bottom above 0) and showing the working: adding uses the least common multiple of the bottoms (`5/30 + 9/30`), multiplying cancels across first (`4/9 * 3/8 = 1/3 * 1/2`) and dividing turns the second fraction upside down; every multiplication and addition is checked before it is done, so an answer too big for a `long long` is reported instead of coming out wrong; each answer is also shown as a mixed number, as a decimal by long division with the repeating digits in brackets (`1/7 = 0.(142857)`, `5/6 = 0.8(3)`), found with a `calloc` array that remembers where each remainder was first seen (1/97 repeats after 96 digits), and as Egyptian fractions with the greedy method (`4/13 = 1/4 + 1/18 + 1/468`)
- `day04_number_bases.c`: a number in binary, octal and hexadecimal, converted with a division loop and checked against `printf`
- `day04_armstrong_perfect.c`: check whether a number is an Armstrong number or a perfect number, and list both kinds up to it (up to 100000), using `%`, `/` and a loop instead of the maths library
- `day04_roman_numerals.c`: convert 1 to 3999 to Roman numerals and back, using a table of values and a check that the numeral is written correctly
- `day04_collatz.c`: the Collatz sequence (halve if even, triple plus one if odd) with its step count and highest value, and the longest sequence up to your number (up to 1000000), using `unsigned long long`
- `day13_birthday_paradox.c`: why 23 people are enough for a better than even chance that two share a birthday (and 60 give over 99%), worked out as 1 minus the chance that all birthdays are different (`365/365 x 364/365 x ...`, a product in a loop with `double`) and then tried on thousands of random classes made with `rand` and a seed, each checked with an array of 365 flags; a table puts both side by side with a bar of `#`, one class size also shows the much smaller chance that someone shares YOUR birthday and the number of pairs, and you can ask how many people are needed for a chance you choose (every day is taken as equally likely, so it is a model, not real data)
- `day09_big_numbers.c`: numbers too big for `long long`, kept as arrays of digits stored backwards (`digit[0]` is the ones), to add and multiply numbers of up to 100 digits the way it is done on paper, and to work out factorials up to 1000! (2568 digits) and powers of 2 up to 2^9000, printed with commas and checked against `unsigned long long` for 2! to 20!
- `day11_integration.c`: the area under a curve (x^2, x^3 - 2x + 1, x^4, 1 / x^2 or 4 / (1 + x^2)) between two numbers, cut into strips and added up with the midpoint, trapezium and Simpson rules; each rule takes the curve as a function pointer (`typedef double (*Func)(double)`) and the rules sit in a table of function pointers, so one loop tries all three; the exact area from another function pointer (b^3/3 - a^3/3 for x^2, and pi for 4 / (1 + x^2) from 0 to 1) shows each rule's error, and a table of errors as the strips are doubled shows the midpoint and trapezium errors getting 4 times smaller and Simpson's 16 times (it is exact for x^3 but not x^4), all without the maths library
- `day12_roots.c`: where a curve crosses zero (such as x^3 - 2x - 5 = 0, the square root of 2, or the square or cube root of a number you type), found step by step in three ways printed side by side: bisection halves a range where the sign changes (slow, about 42 steps, but it never fails), Newton follows the tangent with `x = x - f(x) / f'(x)` (about 6 steps, as the right digits double each time) and the secant method uses the line through the last two points; each curve and its slope are function pointers in a table of structs and the three methods are a table of function pointers, and the program shows how each can fail: bisection when both ends have the same sign, Newton on a flat spot (x^3 - 3x + 1 from 1) or jumping between 0 and 1 for ever (x^3 - 2x + 2 from 0, found by comparing with the x of two steps ago), and the secant creeping along from a bad start, with a stopping rule that is relative to the size of x
- `day11_coin_change.c`: pay an amount (up to 10000) with the fewest coins using dynamic programming, for Indian money or any coins you type (such as `1 3 4`); `best[a] = 1 + the smallest best[a - c]` is filled from 1 up, a second array keeps the last coin of each best answer so the coins can be listed, and for amounts up to 20 the whole table is printed; it compares the answer with taking the biggest coin first (with `1 3 4`, 6 is 4 + 1 + 1 that way but 3 + 3 is best, and `3 5` gets stuck on 9) and counts the ways to make the amount by adding the coins to a second table one at a time, saying "more than" when the count no longer fits in an `unsigned long long`
- `day12_knapsack.c`: pack a bag for the trip home (1 to 20 kg, Enter for 10) with the things that give the most points without going over the weight, the 0/1 knapsack problem: weights are kept in whole units of 100 g, `best[i][w]` is the most points from the first i things in w units, and each box is the bigger of leaving thing i (`best[i-1][w]`) or taking it (`best[i-1][w - weight] + points`), so a walk back up the table shows what was taken; the answer is checked against trying all 2^n sets with a bit mask and against a single row filled from the right, and compared with taking the most points per kg first, which misses 3 points at 10 kg; a small example of 4 things draws the whole table, and things can be added (`tiffin 0.7 6`) and removed (the weights and points are only examples)
- `day13_partitions.c`: the partitions of a number, the ways to write it as a sum where the order does not matter (5 has 7: `5`, `4+1`, `3+2`, `3+1+1`, `2+2+1`, `2+1+1+1`, `1+1+1+1+1`), listed for up to 20 with recursion that chooses each part no bigger than the one before (and drawn as rows of dots for small numbers), and counted up to 400 with a 1D table like the number of ways in `day11_coin_change.c` (`ways[i] += ways[i - k]`, going up so a part can be used many times), checked against the listing and against p(100) = 190569292; the same table going down counts partitions into different parts, and choice 3 shows Euler's surprise that there are always as many of those as partitions into odd parts
- `day04_pascal_triangle.c`: Pascal's triangle of up to 15 rows stored in a 2D array and centred with `%*s`
- `day03_time_converter.c`: turn seconds into hours, minutes and seconds with `/` and `%`
- `day04_unit_converter.c`: menu to convert length (km, m, cm, mile, foot, inch) and weight (kg, g, pound, ounce), using a struct and an array of structs
- `day03_temperature.c`: convert between Celsius and Fahrenheit, with a menu and functions
- `day06_pointers.c`: swap two numbers through pointers, next to a version that fails because it only gets copies, and return a quotient and remainder from one function
- `day06_hanoi.c`: Tower of Hanoi for up to 10 disks with recursion, checking the number of moves against 2^n - 1
- `day07_permutations.c`: every order of the letters in a word of up to 7 letters, with recursion and backtracking (swap a letter to the front, order the rest, swap it back), printing each order only once when letters repeat and checking the count against n! / (repeats!)
- `day08_n_queens.c`: place N queens (1 to 12, Enter for 8) on a chess board so that none attack each other, with recursion and backtracking, drawing the first solution (or every one), counting all of them (92 for 8 x 8) and checking columns and diagonals with arrays of flags indexed by `row + column` and `row - column`
- `day10_sudoku.c`: solve a Sudoku (an easy one, a hard one, or 9 rows you type with `.` for empty squares) with recursion and backtracking, using tables of flags for the digits already in each row, column and box (box `(r / 3) * 3 + c / 3`); it says whether the given digits clash, whether there is no solution or more than one, and counts the guesses needed when it always fills the first empty square against the square with the fewest choices left (49558 against 10101 on the hard puzzle)
- `day06_bits.c`: `&`, `|`, `^`, `~` shown in binary, and how to set, clear and flip one bit with a mask
- `day08_permissions.c`: Linux file permissions as 9 bit flags in an `enum`, typed as octal (`754`) or letters (`rwxr-xr--`) and changed like the `chmod` command (`u+x`, `go-w`, `a=r`), turning bits on with `|`, off with `& ~` and testing them with `&`, and showing the bits in groups of 3
- `day09_float_bits.c`: the 32 bits inside a `float`, read through a `union` of a `float`, a `uint32_t` and 4 bytes, split with `>>` and `&` into the sign, exponent and mantissa and rebuilt into the exact value the float holds (0.1 is really 0.100000001490116...), with zero, tiny numbers, infinity and NaN, the byte order of the computer, and why `0.1 + 0.2 == 0.3` cannot be trusted
- `day10_subsets.c`: every subset of up to 16 numbers typed on one line, found by counting a mask from 0 to `2^n - 1` and taking number i when `(mask >> i) & 1` is 1, used to list the subsets of a short list with their sums, find every subset that adds up to a target and the one with the fewest numbers (counting 1 bits with `mask & (mask - 1)`), and walk the subsets in Gray code order (`mask ^ (mask >> 1)`) so one number goes in or out at each step
- `day11_crc32.c`: the CRC-32 check number that zip files and PNG pictures use to catch damaged data, worked out on 32-bit `uint32_t` numbers two ways: bit by bit (XOR each byte in, then 8 times shift right and XOR with `0xEDB88320` when the low bit was 1) and with a table of 256 numbers made once, so each byte needs one lookup; it checks that both give `CBF43926` for `123456789`, gives the CRC and size of each file named on the command line (`./day11_crc32 notes.txt day11_crc32.c`, read in `"rb"` mode 4096 bytes at a time), and with no file names shows the CRC of typed lines in bits next to the CRC with one bit of the text changed, counting how many of the 32 bits differ
- `day12_cellular_automaton.c`: one-dimensional cellular automata, a simpler cousin of the Game of Life: a row of 64 cells (with joined ends) printed one generation under the other, where each cell's next state comes from its left neighbour, itself and its right neighbour, a 3-bit pattern from 0 to 7, so a rule is just 8 bits (`(rule >> pattern) & 1`), shown as its table of patterns; try Rule 30 (chaos from one cell), 90 (the Sierpinski triangle, which dies out completely at generation 32 on 64 cells), 110 (moving patterns) or 184 (traffic), from one cell or random cells with a seed; the whole row is one `uint64_t`, so the program keeps every generation and finds when one comes back with a single `==`, says how often it then repeats, counts the living cells with `row &= row - 1`, and prints the middle column as bits

### Money and everyday calculations

- `day03_bill_split.c`: split a bill with a tip between friends, asking again on bad input
- `day03_cash_notes.c`: break an amount in rupees into the fewest notes and coins using an array
- `day13_number_words.c`: an amount such as `1234567.50` written in words for a cheque, both the Indian way (`12,34,567.50`, twelve lakh thirty-four thousand five hundred sixty-seven rupees and fifty paise) and the international way (`1,234,567.50`, one million two hundred ...), up to 15 digits; one recursive function writes `n / scale` in words, the scale's name and then `n % scale`, given a table of scales (`crore`, `lakh`, `thousand` or `trillion` ... `thousand`), so above 99 crore the counting starts again in front of `crore`; typed words such as `three crore five lakh twenty` are turned back into a number with a small stack (each scale word adds up the parts smaller than it and multiplies them), which also checks every number from 0 to 200000 both ways
- `day03_electricity_bill.c`: electricity bill with slab rates (the rates are only examples, not real ones)
- `day03_discount.c`: final price after a discount and then tax
- `day03_fuel_cost.c`: cost of a trip from distance, mileage and fuel price, with a round trip option
- `day03_simple_interest.c`: simple and compound interest with a year-by-year table
- `day04_loan_emi.c`: monthly EMI of a loan and a year-by-year table of interest paid, loan repaid and amount still owed (the rates are only examples)
- `day05_savings_goal.c`: how many months to reach a savings goal with a monthly amount and an optional yearly interest, with a month-by-month table and money kept in whole paise (the rates are only examples)
- `day04_bank_account.c`: a tiny bank account with a menu (balance, deposit, withdraw, last 5 transactions), a `struct` passed by pointer, and money kept in whole paise instead of `float`
- `day05_expense_tracker.c`: add up to 20 expenses (a description and an amount like 12.50), list them and show the total, with money kept in whole paise instead of `float`
- `day03_bmi.c`: calculate BMI from weight and height and show its category with an `if` / `else if` chain
- `day03_grade_calculator.c`: average of five marks and a letter grade (the grade limits are only examples)
- `day04_attendance.c`: attendance percentage, and how many classes in a row you need to reach 75% (or how many you can still miss), using whole-number maths (the 75% is only an example, check your college)

### Arrays, sorting and searching

- `day04_grades.c`: marks in up to 10 subjects stored in arrays, with a grade for each, the average, and the highest and lowest mark (the grade limits are only examples)
- `day04_array_stats.c`: smallest, largest, sum, mean, median and mode of up to 20 numbers, sorting a copy of the list so the original order is kept
- `day04_sort_marks.c`: sort up to 20 marks from highest to lowest with bubble sort, showing the list after every pass and stopping early when a pass makes no swaps
- `day04_search.c`: linear search of up to 20 numbers that prints every position where the value is found and how many times it appears
- `day04_binary_search.c`: binary search in a sorted list of up to 20 numbers, showing every step
- `day04_matrix_add.c`: add two matrices of up to 5 x 5 numbers with 2D arrays and nested loops, and print them as tables
- `day04_matrix_multiply.c`: multiply two matrices of up to 4 x 4 numbers with three nested loops
- `day13_magic_square.c`: magic squares of any size from 1 to 20 (there is none of size 2), where the numbers 1 to n x n are used once and every row, column and diagonal adds up to n (n x n + 1) / 2, made three ways in a 2D array: the Siamese way for odd sizes (one up and one right each time, wrapping round with `%`, and one down when the square is taken), swapping `v` with `n x n + 1 - v` on the diagonals of each 4 x 4 block for multiples of 4, and Strachey's way for 6, 10, 14 ... (four odd squares with some columns swapped); every square is checked line by line, and you can type a square to have it checked, with what is wrong shown
- `day10_determinant.c`: the determinant of a matrix (type one up to 5 x 5, a random one up to 10 x 10 with a seed, or a singular example) found two ways and counted in multiplications: cofactor expansion along the top row with recursion on smaller matrices copied out of a `struct`, which grows like n! (2634477 multiplications for one 10 x 10 matrix), and Gaussian elimination with the biggest number in the column as pivot and a sign flip for each row swap, which grows like n^3 (340 for the same matrix); it checks that the two agree and says when the matrix is singular (determinant 0)
- `day05_stack.c`: a stack of up to 8 numbers built on an array inside a `struct`, with push, pop and show, passing a pointer to the struct and checking for a full or empty stack
- `day06_sort_compare.c`: selection sort and insertion sort on the same list, showing every step and counting the comparisons
- `day07_merge_sort.c`: merge sort with recursion, showing every split and merge for up to 16 typed numbers, and counting comparisons on up to 20000 random numbers against insertion sort, with a helper array from `malloc`
- `day08_quick_sort.c`: quick sort with recursion, showing every partition around the pivot for up to 16 typed numbers, and counting comparisons on 5000 random, sorted and backwards numbers with the last or the middle number as pivot, to show why a sorted list makes the last-number pivot as slow as bubble sort
- `day09_heap_sort.c`: heap sort with a max heap kept in a plain array (the children of index `i` are at `2*i + 1` and `2*i + 2`), showing every sift down, the heap drawn row by row and the sorted part growing at the end for up to 15 typed numbers, and counting comparisons on 20000 random, sorted and backwards numbers to show that the starting order hardly matters
- `day11_radix_sort.c`: sorting without comparing: radix sort of up to 16 typed numbers from 0 to 999999 (Enter for an example) does one counting sort per digit, ones first, showing how many numbers have each digit and the list after every pass; each pass counts the digits into `count[10]`, adds the counts up into places and fills a helper array from `malloc` going backwards, so equal digits keep their order (a "stable" sort, which is why the earlier digits stay sorted); a counting sort of students by mark from 0 to 100 shows names with the same mark staying in their typed order, and 20000 random numbers are sorted in 6 passes and checked against `qsort`, whose compare function counts its calls
- `day07_function_pointers.c`: sort the same list in five orders (smallest first, largest first, closest to zero, even numbers first, by last digit) with `qsort`, picking the compare function from a table of function pointers
- `day13_vending_machine.c`: a vending machine as a state machine: it is always WAITING, PAYING or open for SERVICE, and each pair of a state and an event (a coin, choosing an item, cancel, the service key) has its own small function in a 2D table of function pointers (`next = table[state][event](&machine, argument)`, filled with designated initializers), so choosing an item asks for money, sells it or refills it depending on the state, and every change is printed (`WAITING --coin--> PAYING`); change comes from the limited coins inside with a recursive search that backs up when the biggest coin first gets stuck (Rs 6 from one Rs 5 and three Rs 2 coins), and a sale is refused when no change can be made; `d` runs a demo through every state (the items and prices are only examples)
- `day12_my_qsort.c`: my own `qsort` and `bsearch` that work on any type, to see how the library can sort a `struct` it has never heard of: the array comes in as a `void *` with the size of one element, element i is found at `(unsigned char *)base + i * size`, elements are moved with `memcpy` (an insertion sort, with one element kept in a `malloc` buffer), and a compare function pointer is the only part that knows the real type; it is checked against `qsort` on `int`, `double`, strings (an array of `char *`, so the compare function gets a `char **`), students sorted by mark and then name, and 200 random numbers, with the compares counted for both; the binary search is checked against `bsearch`, finds a student by a whole `Student` key, and searches typed numbers; it also shows why `return x - y;` is a wrong compare function, because `INT_MAX - INT_MIN` does not fit in an `int` and the list comes out in the wrong order, while `(x > y) - (x < y)` is always right
- `day06_transpose.c`: transpose of a matrix of up to 5 x 5 numbers, a check for symmetry and the sum of the main diagonal
- `day06_dynamic_array.c`: a list that grows as you type, using `malloc`, `realloc` and `free`, with a check for `NULL`
- `day12_memory_pool.c`: my own `malloc` and `free` on an array of 1024 bytes, drawn as a map with `|` for each 8-byte header, the block's letter for bytes in use and `.` for free bytes: every block starts with a `struct` header holding its size and whether it is used, so the next block is at `this one + sizeof(Header) + size`; `my_malloc` rounds up to 8 bytes (the array sits in a `union` with `max_align_t` so it is lined up for any type), takes the first free block that is big enough and splits off the rest, and `my_free` steps back to the header, marks it free and merges it with a free neighbour on either side; unlike the real `free`, it notices a double free and an address in the middle of a block; each block is filled with its letter by `memset`, and after every change the program checks that no letter was overwritten and that the sizes add up to 1024; a demo takes 14 blocks and gives back every second one, so a request for 200 bytes fails with 512 bytes free (fragmentation) until merging makes a gap of 440
- `day08_spiral_matrix.c`: a matrix of any size up to 20 x 20 chosen while the program runs, made with `malloc` as an array of row pointers (`int **`), filled with numbers in a spiral and turned a quarter turn clockwise into a new matrix, freeing every row and then the pointers
- `day13_sparse_matrix.c`: sparse matrices (mostly zeros) kept as an array of `struct` triples (row, column, value) from `malloc`, only for the numbers that are not 0, in order of row and then column, with the memory used both ways; transposed two ways with the steps counted (looking through every triple for each column, or the fast way that counts each column first so every triple goes straight to its place), added by walking both lists at once like the merge in merge sort, and multiplied by transposing the second matrix so a row times a column is again a walk along two sorted lists; a random matrix (up to 200 x 200, with a seed) or one you type, and every answer is checked against the plain way with full 2D arrays
- `day06_queue.c`: a circular queue of 5 places built on an array, wrapping around with `%` (first in, first out, the opposite of `day05_stack.c`)
- `day11_bank_queue.c`: a day at a bank played out minute by minute: each minute someone may come in (with the chance you choose) needing 2 to 6 minutes, and joins one line for 1 to 5 counters; the line is a queue built as a linked list with pointers to the front and the back, so joining and leaving are both quick and it never fills up; it prints the first 20 minutes, then the number served, the average and longest wait, the longest line, who was still waiting when the doors closed and how busy the counters were, and plays the same day (same seed) again with 1 to 5 counters to show how one counter too few makes the line grow all day
- `day07_brackets.c`: check that every `(`, `[` and `{` is closed in the right order, with a stack that remembers the line and column of each opening bracket; give it a file name (`./day07_brackets day07_bst.c`) to check a C program, skipping brackets inside strings and comments, or none to type lines
- `day08_postfix.c`: turn a sum such as `(3 + 4) * 2` into postfix (`3 4 + 2 *`) with the shunting yard idea and a stack of signs, then work it out with a stack of numbers, showing both stacks at every step and checking for missing numbers, unclosed brackets, division by zero and answers that are too big
- `day07_bst.c`: a binary search tree with insert, search (showing the path taken), printing in sorted order and a sideways drawing, using recursion and a `struct` with `left` and `right` pointers
- `day12_avl_tree.c`: an AVL tree, a binary search tree that keeps itself balanced so it never turns into a long chain like `day07_bst.c` does with numbers in order: each node keeps its height, and after every insert or delete the recursion walks back up and, at a node whose left and right heights differ by 2, turns the tree with one rotation (left-left or right-right) or two (left-right or right-left), saying which; delete with two children copies in the smallest number of the right side; the tree is drawn sideways with the balance of each node that is not exactly balanced, and is checked after every change (in order, right heights, every balance -1, 0 or 1); 20000 random inserts and deletes are checked at the start, and inserting 1 to 10000 in order gives a height of 10000 for a plain tree but 14 for the AVL tree
- `day08_hash_table.c`: a phone book in a hash table of 13 buckets, where the djb2 hash of a name (capitals ignored) picks the bucket and names in the same bucket are chained in a linked list; add, change, find (showing how many entries were looked at) and remove names, and draw every bucket with its chain
- `day12_page_replacement.c`: which page leaves memory when a new one is needed and every frame is full, with a line for each page used showing the frames, hit or miss and the page thrown out: FIFO throws out the first page in (a circular queue in an array), LRU the page not used for the longest time (a doubly linked list from the newest use to the oldest, where a hit moves the page to the front and `node_of[page]`, an array of pointers, finds its node without walking the list), and OPT the page needed again furthest ahead, which needs to know the future but gives the fewest misses possible (15, 12 and 9 misses for the textbook example with 3 frames); a table of misses for 1 to 8 frames marks with `!` when FIFO misses more with one more frame, Belady's anomaly (`b` gives `1 2 3 4 1 2 5 1 2 3 4 5`: 9 misses with 3 frames, 10 with 4)
- `day11_trie.c`: a trie (prefix tree) that finishes words, starting with 58 C keywords and library functions; each node is a `struct` with 26 child pointers (`child[letter - 'a']`) and an end-of-word flag, so finding a word takes one step per letter however many words there are; finish a word by walking down its first letters and listing every word below in A to Z order with recursion, find a word (and how many longer words start with it), add or remove several words at once (capitals become small letters, and words with other characters or over 30 letters are skipped with the reason), where removing frees every node on the way back up that no longer leads to a word, and show how many nodes and bytes the trie uses
- `day10_expression_tree.c`: turn a sum such as `2 + 3 * (4 - 1)` into a tree with a recursive descent parser (an expression is terms joined by `+` or `-`, a term is factors joined by `*` or `/`, a factor is a number, a bracket or a minus sign, so no table of priorities is needed), draw it sideways, print it as infix, postfix and prefix with three recursive walks, work out its value (a division by zero is reported) and `free` every node; a mistake such as an unclosed bracket, a stray `)` or a sum that ends too soon is reported with its place in the line
- `day11_dijkstra.c`: shortest roads between 8 towns (the lengths are only examples) kept as a graph in an adjacency matrix, where `road[a][b]` is the length and 0 means no road; Dijkstra's algorithm finishes the closest unfinished town at each step and tries the roads out of it, printing every step, and the way is printed by following the `from[]` towns back with recursion; a table of every shortest distance is worked out with Floyd-Warshall (can the way from a to b get shorter through town k?) and checked against Dijkstra from every town, and roads can be closed, opened or changed to see the ways change or a town become unreachable
- `day12_spanning_tree.c`: the least network cable to join 9 college buildings so that every one can reach every other (a minimum spanning tree, always 8 cables), found two ways: Kruskal's sorts the possible cables with `qsort` and takes each one unless its two buildings are already joined, which union-find answers with a `parent[]` array (each group is a tree of parent links, `find()` follows them to the top with recursion and points every building on the way straight at the top, and `join()` puts the smaller group under the bigger one), printing `parent[]` after every join; Prim's grows one tree from the admin block with an adjacency matrix and must give the same total; cables can be changed or taken away to see the tree change or a building become unreachable, and a chain of joins shows the two union-find tricks following 8000 parent links instead of 36000 (the lengths are only examples)
- `day11_course_order.c`: an order for 10 college courses with prerequisites (topological sort), with the graph kept as adjacency lists (an array of linked lists, one `malloc` for each arrow from a course to a course that needs it); Kahn's way counts each course's prerequisites and takes every course that is down to 0 in the same semester, using a queue in an array, and a depth-first search with recursion colours courses `WHITE`, `GREY` and `BLACK` (an `enum`) and puts each one in front of everything that needs it, then checks that every prerequisite comes first; add or remove prerequisites by number, and a circle (A needs B and B needs A, or a longer one) is printed course by course from the search's path, while Kahn's way lists the courses that are never ready

### Text and strings

- `day10_string_search.c`: find a word in a text (up to 2000 letters) two ways and count the letter comparisons: the plain way that slides the word along one place at a time, and Knuth-Morris-Pratt, which never goes back in the text because a `fail` table says how much of the word is still matched after a miss (`abcabd` gives `0 0 0 1 2 0`); it lists every place found, overlapping ones too, draws `^` under the first match, checks that both agree, and has a worst case (44130 comparisons against 2971)
- `day04_text_counter.c`: count vowels, consonants, digits, spaces and other characters in a line of text with `<ctype.h>`, then reverse it
- `day05_word_count.c`: count the characters (without spaces), words and vowels in a line, and show the longest word and the average word length, using `<ctype.h>` and an `in_word` flag
- `day05_palindrome.c`: check whether a phrase is a palindrome, ignoring spaces, capitals and punctuation, with two indexes moving towards each other and `<ctype.h>` (`day03_palindrome.c` does numbers)
- `day13_anagrams.c`: anagrams such as `dormitory` and `dirty room` (spaces, capitals and punctuation ignored): two phrases are checked with an array of 26 counts that goes up for the letters of one and down for the other, showing the letters left over when they do not match; a word list (40 built-in words, or a file: `./day13_anagrams words.txt`) is put into groups by giving each word a key of its letters in order (`listen`, `silent` and `enlist` all have `eilnst`) and sorting by key with `qsort`, and the words that can be made from your letters are found by checking that no letter is needed more times than you have it
- `day04_caesar_cipher.c`: encode or decode a line of text by shifting letters along the alphabet, using `<ctype.h>` and `%` to wrap from Z to A (a puzzle, not real security)
- `day05_run_length.c`: run-length encoding, turning `aaabccdddd` into `a3b1c2d4` and back again, with checks on bad input (a way to shrink text, not to hide it)
- `day05_password_check.c`: check the length and kinds of characters (capitals, small letters, digits, symbols) in a sample password and give a score out of 6; never type a real password (the scoring is only a simple example)
- `day06_string_functions.c`: `strlen`, `strcpy`, `strcat` and `strcmp` written by hand with loops, and checked against `<string.h>`
- `day08_word_frequency.c`: the most common words in a text file (`./day08_word_frequency story.txt 25` shows the top 25, and no file name means you type lines), ignoring capitals and keeping words like `don't` whole, with a list of structs that grows with `realloc` and is sorted by `qsort` on two fields (most common first, then A to Z)
- `day10_morse_code.c`: turn text into Morse code (`HELLO` is `.... . .-.. .-.. ---`, with ` / ` between words) and back, and draw how it sounds with `=` for sound and `_` for silence (a dash is 3 units, the gap between words 7); encoding looks the letter up in an array of strings, and decoding walks a binary tree kept in a plain array (start at index 1, a dot goes to `2 * i` and a dash to `2 * i + 1`), showing `?` for a pattern that is not a letter or digit
- `day11_huffman.c`: Huffman coding of a line of text (Enter for an example): count each character, then keep joining the two nodes with the smallest counts under a new node, taken from a min heap of pointers kept in an array, until one tree is left; the path from the root to a leaf (0 for left, 1 for right) is that character's code, so common characters get short codes; it shows the joins, the tree on its side, a table of codes, the text as bits and how much smaller it is than 8 bits a character (46.9% for the example), then decodes the bits by walking the tree and checks that the same text comes back
- `day11_diff.c`: what changed between two texts, like the `diff` tool, found with the longest common subsequence and dynamic programming: a table `L[i][j]` filled from the bottom right holds the longest run of lines (or letters) that the ends of both texts share in order, and a walk from `L[0][0]` prints each line as kept, removed (`-`) or added (`+`) with its line numbers; compare two files (`./day11_diff old.c new.c`, up to 300 lines, with Windows and Linux line ends treated the same), two versions of a small built-in program, or two words with the whole table drawn (`kitten` and `sitting` share `ittn`) and a count of how many calls plain recursion needs for the same answer (5408311 for two 12-letter words with nothing in common, against 169 boxes)
- `day12_edit_distance.c`: the edit distance (Levenshtein distance) between two words, the fewest letters to insert, delete or replace (`kitten` to `sitting` is 3), with dynamic programming: `d[i][j]` for the first i letters of one word and the first j of the other comes from the box above, to the left or above-left, so the table is filled row by row and drawn, and a walk back from the bottom right corner lists every change in order; unlike `day11_diff.c`, a letter can also be replaced, and a second version counts swapping two letters next to each other as one change (`teh` to `the` is 2, or 1 with swaps); 9 pairs with known answers are checked at the start, and a spelling checker looks up each word of a line in a list of 75 words and suggests the closest ones (`pionter`: did you mean pointer?), at most 2 changes away, or 1 for words of up to 3 letters
- `day11_base64.c`: Base64, the way email and web pages write any bytes with only `A-Z`, `a-z`, `0-9`, `+` and `/` (another way to write the bytes, not a secret code): every 3 bytes are joined into 24 bits with `<<` and `|` and cut into 4 groups of 6 with `>>` and `& 63`, with `=` at the end when the last group is short (`Man` is `TWFu`, `ab` is `YWI=`), and the bits of the first group are printed so the cut can be seen; decoding looks each character up in a table of 256 values made once (-1 for anything else) and says exactly what is wrong with bad input (a length that is not a multiple of 4, a character that is not Base64, or `=` that is not at the end); the 7 standard examples are checked at the start, and a file named on the command line (`./day11_base64 notes.txt`, read in `"rb"` mode) is printed in lines of 76 characters, the same as the `base64` tool
- `day11_my_printf.c`: my own small `printf` with `<stdarg.h>`, to see how a function can take any number of arguments: `va_start`, `va_arg` and `va_end` read them one by one, the format string says how many there are and what type each is (a `char` arrives as an `int`), `%d`, `%u`, `%x`, `%c`, `%s`, `%%` and `%b` (binary) are understood with a width such as `%5d` or `%-8s`, digits are put in an array backwards, and the text is written into a buffer that is never overrun but still counts the full length; it is checked against `snprintf` in 22 cases (including `INT_MIN` and a buffer that is too small), `sum_of()` is told how many numbers follow and `max_of()` stops at a `-1`, `log_line()` passes its `va_list` on like `vprintf`, and a typed number is shown in decimal, hexadecimal, binary and as a character

### Structs, menus and files

- `day05_student_records.c`: store up to 10 students (name and mark) in an array of structs, then list them with the class average, using `fgets` for names with spaces (too-long names are cut, bad marks are asked again)
- `day05_todo_list.c`: add up to 15 tasks, list them with `[x]` for done and `[ ]` for to do, and mark a task as done by its number, using an array of structs with a `done` flag (the list lives in memory only)
- `day05_notes.c`: save short notes to `notes.txt` with `fopen` in append mode and read them back, checking that the file opens (the file is created in the folder you run the program from)
- `day06_linked_list.c`: a linked list with add, remove and reverse, using a `struct` that points to the next one, and `malloc` and `free` for each node
- `day08_playlist.c`: a music playlist as a doubly linked list (each song points to the next and the previous one), with add, next, previous, move a song up, remove, the total time, and printing it forwards from the first song or backwards from the last
- `day09_josephus.c`: the Josephus problem (n people in a circle, every k-th one leaves, who is left?) with a circular linked list whose last node points back to the first, keeping a pointer to the person before the one counted so a node can be taken out, and checking the survivor with the recursive formula `f(n) = (f(n - 1) + k) % n` (and `2 x extra + 1` when k is 2)
- `day11_list_sort.c`: merge sort on a linked list that only changes `next` pointers, so no helper array is needed (unlike `day07_merge_sort.c`): a slow pointer moving 1 node and a fast one moving 2 find the middle to split at, and the merge hooks each smaller front node onto the end through a `Node **tail`; it shows every split and merge for up to 16 typed numbers and counts the comparisons for 20000 random ones; the same two speeds find a loop made on purpose (the last node pointing back to node 4) with Floyd's tortoise and hare, then give the length of the loop and the node where it starts, and the loop is broken so every node can be freed
- `day09_undo_redo.c`: a tiny line editor (add, insert, change and delete lines) with undo and redo, where every change is a `struct` that remembers the line and the text before and after, kept on two stacks built as linked lists: undo moves the newest change from one stack to the other and runs it backwards, redo moves it back, and a new change empties the redo stack
- `day08_polynomial.c`: type two polynomials such as `3x^2 + 2x - 5` and get their sum, product and derivative, with each term a node of a linked list kept in order of power; one `add_term` function (using a `Term **` so it can change the head of the list) joins terms with the same power and removes a term that becomes 0, and the value at a chosen x is worked out with Horner's rule and checked against P(x) x Q(x)
- `day07_shapes.c`: circles, rectangles and squares with their area and perimeter, using an `enum` for the kind of shape and a `union` for its sizes, and `sizeof` to show that a union only takes the room of its biggest member
- `day08_dates.c`: a `struct` for dates typed as `DD-MM-YYYY`, checked fully (month lengths and leap years), with the day of the week, the day of the year, the days between two dates, and the date a number of days before or after, by turning a date into a count of days from 1 January of year 1 and back
- `day06_file_count.c`: count the lines, words and characters in a text file and find its longest line, reading with `fgetc` until `EOF`
- `day10_bmp_image.c`: draw the Mandelbrot set into a `.bmp` picture (any size from 16 x 16 to 4000 x 4000) that any picture viewer can open, writing the 14-byte and 40-byte headers and the pixels one byte at a time with `fputc` in `"wb"` mode, with numbers stored lowest byte first using `>>` and `&`, pixels in blue, green, red order, rows from the bottom up and each row padded to a multiple of 4 bytes; it shows a small text preview first, then reads the header back with `fread` to check the size, width and height against the real file
- `day07_binary_file.c`: save student records (roll number, name, marks) in the binary file `students.dat` with `fwrite`, list them with `fread`, and change one record's marks in place by jumping to it with `fseek`
- `day08_csv_marks.c`: read a class's marks from a CSV file (a header line of subjects, then one student per line; with no file a sample `marks.csv` is written), skipping and naming bad lines, then print each student's total and average, each subject's average and best mark, and the topper, and write `marks_report.csv` with total and average columns; each line is split at its commas by hand instead of `strtok`, so an empty field (`Asha,91,,88`) is caught instead of shifting the marks
- `day07_command_line.c`: take numbers when the program starts (`./day07_command_line 12 7 -3 40`) through `argc` and `argv`, check each one with `strtol`, and print the count, sum, smallest, largest and average
- `day12_mini_grep.c`: a small `grep` that prints the lines of text files with a word in them (`./day12_mini_grep -n -w int day12_mini_grep.c`), or of typed lines when no file is named; the options `-i` (ignore capitals), `-n` (line numbers), `-c` (only count the lines), `-v` (lines without the word), `-w` (whole words only, so `int` does not find `print`) and `-m` (mark each place with `[` and `]`) are read from `argv` into bit flags and can be joined (`-in`), and `--` ends them; with several files each line starts with its file name, errors go to `stderr`, and `main` returns 0 if a line matched, 1 if none did and 2 for a missing file or a bad option, the same as `grep`; a line of any length is read with `fgets` in pieces into a buffer that grows with `realloc`, and Windows line ends are removed
- `day13_sort_lines.c`: a small `sort` that prints the lines of text files (or typed lines) in order, with the options `-r` (reverse), `-n` (by the number at the start, so 9 comes before 10), `-f` (ignore capitals), `-u` (print lines that compare the same only once), `-k N` (by the N-th word) and `-c` (only check the order, ending with 1 when a line is out of place); the lines go into an array of structs that doubles with `realloc`, each line is read a character at a time into a buffer that also doubles (so lines and files can be any length), and `qsort` uses one compare function that looks at the options, with each line's place in the input deciding between equal lines so the output is the same everywhere (`./day13_sort_lines -k 3 -rn marks.txt`)
- `day08_hex_dump.c`: show the bytes inside any file, 16 to a line, in hexadecimal and as text, like the `xxd` tool (`./day08_hex_dump notes.txt 64` shows the first 64 bytes), opening the file in binary mode with `"rb"` and reading with `fread` into an `unsigned char` buffer, then counting line ends to tell a Windows text file (`0D 0A`) from a Linux one (`0A`)

### Games

- `day03_guess_number.c`: guess a secret number from 1 to 100 in 7 tries, using `rand` and `srand`
- `day05_rock_paper_scissors.c`: rock, paper, scissors against the computer with `rand` and a score of wins, losses and draws
- `day05_tic_tac_toe.c`: tic-tac-toe for two players on a 3 x 3 2D array, with a table of the 8 winning lines, a score across games, and checks for taken squares and bad input
- `day07_hangman.c`: guess a secret word about computers one letter at a time before the drawing is finished (6 wrong guesses), using an array of strings, an array of 26 flags indexed by `letter - 'a'`, and a score across games
- `day10_nim.c`: the game of Nim with heaps of 3, 4 and 5 stones against a computer that plays perfectly: you take any number of stones from one heap (`2 3`) and whoever takes the last stone wins; the computer XORs the heap sizes into a nim-sum and takes stones from the heap where `h ^ nim_sum` is smaller than `h`, so the nim-sum is 0 after each of its moves, and the program checks every typed move (two numbers, a real heap, a number of stones that is there) and keeps a score
- `day13_lights_out.c`: Lights Out on a 5 x 5 board, where pressing a light switches it and its neighbours and the aim is to switch them all off; the whole board is the 25 low bits of one `uint32_t` (row r, column c is bit `r * 5 + c`), so a press is one `^` with a mask worked out at the start; the solver presses each of the 32 possible top rows and then "chases the lights" down (a light still on can only be switched off from the row below), keeping the shortest way that leaves the bottom row dark, for a hint (`h`) or the whole answer (`s`); a seed number brings back the same game, a board you type is checked first, and choice 3 shows the 4 sets of presses that change nothing, which is why only 1 board in 4 can be solved
- `day12_bulls_and_cows.c`: Bulls and Cows with a secret of 4 different digits (for `0472`, the guess `2470` has 2 bulls in the right place and 2 cows in the wrong place), played both ways: you guess the computer's secret in 10 tries and are told how many secrets are still possible, or the computer guesses yours by starting from a list of all 5040 secrets and keeping only those that would give the same answer to each of its guesses, so it says when your answers cannot all be true; it can also play itself for every secret (5.56 guesses on average and 9 at most); each code's digits are kept as a bit mask, so the cows are the 1 bits of `mask_a & mask_b` (counted with `mask & (mask - 1)`) minus the bulls, and a seed number brings back the same games
- `day08_minesweeper.c`: Minesweeper on a 9 x 9 board with 10 mines, where opening a square with no mines around it opens all its neighbours with a recursive flood fill; flag squares with `f 3 7`, the first square opened is never a mine, and a seed number brings back the same game
- `day11_game_2048.c`: the game 2048 on a 4 x 4 board, moving with `w`, `a`, `s` and `d` (several at once, such as `wasd`); only one function really moves tiles, `slide_left()`, which packs a line of 4 to the left and joins equal neighbours once (`2 2 2 2` becomes `4 4 0 0`), and the other directions copy a row or column into a line in the order the tiles move, slide it and copy it back; a new 2 or 4 appears after each move that changes something, the game says when you make 2048 (you can keep going) and when no moves are left, the slide is checked on 6 lines before the game starts, and a seed number brings back the same game
- `day09_connect_four.c`: Connect Four on a 6 x 7 board for two players or against the computer, where a piece falls to the lowest empty square of its column and a win is found by counting matching pieces both ways along the 4 lines through the piece just dropped; the computer wins if it can, blocks you, avoids giving you a win on top of its piece and likes the middle columns, and a seed number brings back the same game

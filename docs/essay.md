# Essay: Automotive Diagnostic Log Analyzer

## The project

Before choosing a project, I researched MBition. MBition builds the software platform for
Mercedes-Benz vehicles, including a reusable, hardware-independent infotainment platform that goes
into real car lines. I wanted my project to connect to that world, so I chose a tool for automotive
diagnostic logs. It also connects to my own background: I have worked with Linux in my professional
experience, and my master's in data analytics is about turning raw data into useful information,
which is exactly what a log analyzer does.

The result is a small command-line tool for Linux, written in C++17. It reads a log file where every
line has a timestamp, a severity, a component and a message. It counts the entries by severity, can
filter them, and answers the question I care about most: which errors keep coming back? Lines that
break the format never stop the program; they are listed with their line number and the reason.

I am most proud of two things. First, the tool works on real data, not only on my own examples. I
used a public dataset of OBD-II recordings from 14 cars, converted it into my format, and the
analyzer read all 47,878 lines without a single malformed one. It showed that one Volkswagen Polo
reported the same oxygen sensor fault, P0133, more than 6,000 times. That is exactly the kind of
pattern the tool is meant to find. Second, the requirements are traceable: every requirement in
`docs/requirements.md` points to the code that implements it and to the named tests that prove it.

## Organization

The code has three modules. `core` parses a single line and collects the counts, `cli` turns the
command-line arguments into settings, and `reporting` turns the result into text. Each module is its
own CMake library, and the dependencies only go one way: `cli` and `reporting` use `core`, and
`core` uses nothing above it. Only `main.cpp` reads files and writes to the console. So every module
can be tested with plain values, without files or a terminal.

For testing I asked myself where this program is most likely to go wrong. The answer was the parser,
because it reads input I don't control. So the 49 unit tests focus on boundaries and bad input:
23:59:59 against 24:00, leap years, exactly one against exactly two occurrences, unknown severities,
missing fields. The 27 Python component tests run the finished program from the outside and check
what a script would rely on: the report, the error messages on standard error, and the exit codes.
They also feed it random binary data and a 200,000-line file. I used two kinds of data on purpose.
Small hand-written files give exact expected answers, which is what makes a test meaningful. The
real dataset cannot give exact answers, but it proves the tool copes with real input. There are also
things I chose not to test. A disk failure in the middle of a file is hard to simulate reliably, and
I did not aim for a coverage percentage. I would rather know why each test exists.

For documentation I separated the readers. The README is for someone who wants to use the tool,
CONTRIBUTING is for someone who wants to change it, and the roadmap records what I left out and why.
Every push to GitHub builds the project with GCC and Clang, treats warnings as errors, enables
AddressSanitizer and UndefinedBehaviorSanitizer, and runs all the tests.

## Technological decisions

**C++17 and CMake.** I chose C++17 because every current Linux compiler supports it, and it already
has what I needed: `std::optional`, `std::string_view` and `std::filesystem`. A newer standard would
have made building on older systems harder for little gain. For the build I used CMake, with
GoogleTest downloaded at a fixed version through FetchContent, so nobody has to install it by hand
and everyone gets the same version. The component tests use Python's built-in `unittest`, so they
need no extra packages.

**A command-line tool, not a GUI.** I would defend two decisions in particular. The first is
building a command-line tool instead of a graphical one. A command-line tool fits Linux, scripts and
CI pipelines, and it can be tested completely. A GUI would have added a large dependency and code
that is much harder to test, for very little value in a first version. The second is handling errors
as return values instead of exceptions. In real logs, a broken line is normal, not exceptional. So
the parser returns either a valid entry or a clear reason, for example `unknown severity 'FATAL'`,
and the program simply continues.

The streaming design was the other important choice. The program reads one line at a time and keeps
only counters, never the whole file. In a release build it processed about one million lines (around
70 MB) in 0.17 seconds and used about 4 MB of memory. The trade-off is that memory still grows with
the number of different error messages, which I have written down in the roadmap.

## Problems along the way

The real data was messier than anything I had invented. Of its 60,439 rows, 12,925 were completely
empty, some cells contained several fault codes stuck together, like `P0079P2004P3000`, and some
rows listed codes while the same row said there were none. I handled and documented each case
instead of quietly cleaning it away.

The other problem was a build error. When I added the command-line module, all tests suddenly showed
"Not Run". The real cause was an `undefined reference` from the linker, because the test program was
not linked to the new library. Since then I read the build output first, and I see the CMake targets
as part of the architecture.

## With hindsight

I would look at real data first. It showed problems my own examples never had, and it should shape
the input format, not only test it afterwards. I would also make the requirements precise earlier.
My first version said "identify recurring errors" without saying how often an error has to occur. I
only fixed that after the code existed. Finally, for the parser I would write the test cases before
the code. For input validation, the tests are really the specification.

## How I worked

I used AI assistants to write much of the code and documentation drafts under my direction. I
decided the scope, built and tested everything on my machine, fixed the problems that came up, and
reviewed all of it before committing. Working this way taught me to check generated code critically.
For example, I questioned a test-data decision, asked for real data instead of only invented
examples, and caught a planning reference that had slipped into a document.

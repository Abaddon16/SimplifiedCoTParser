# Zero-Allocation Telemetry Wire Parser & Router

A small tinker project focused on learning the basics of C++ and how it differs from Java development.

Some formatting decisions were explicitly made in the `.clang-format` to ease my transition from Java development, such
as `NamespaceIndentation: All` to allow me to more easily track the scope of the namespace for now.

---

## Project Goals

* **Language standard:** C++20 standard libraries only.
* **No 3rd Party:** Limit functionality to home-rolled or standard features.
* **No heap allocations in the parser.** The parser must not allocate anything.
* **No exceptions.**

### Phase 1

Build a zero-allocation parser for simplified Cursor-on-Target (CoT) / tactical telemetry wire messages.  
Coming from Java, this project targets the knowledge gap between `String.split()` / `Double.parseDouble()` (heap
allocations and throwing exceptions) and modern C++20 value-oriented, non-allocating parsing.

The first phase parser will ingest a "raw wire buffer", slice tokens without copying bytes, convert numeric fields
safely without exceptions, and return a validated domain struct or signal failure.

Further details in `phase1/Phase1.md`.

### Phase 2

Route each parsed packet to a handler chosen by its CoT type, using `std::unique_ptr` for exclusive ownership -
something foreign to Java.  
Explore polymorphism and ownership: in Java the garbage collector cleans up handlers, but C++ requires the developer
to decide the lifetime, and `std::unique_ptr` makes that explicit.

The parser itself stays zero-allocation. Only handler creation and report formatting allocate.

Further details in `phase2/Phase2.md`.

---

## Build & Run

- Prerequisites
    - CMake 3.20+ & C++20 compiler (Ninja & GCC13 tested)
- Commands
    - configure (once). Build type matters: Debug adds `-Werror` and assertions, Release is `-O3`
        - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`
    - build everything: 2 libraries, 2 demos, and 4 tests
        - `cmake --build build`
    - run the tests
        - `ctest --test-dir build --output-on-failure`
    - run the Phase 1 demo: reads one packet per line from `stdin`
        - `echo "ALPHA-1|a-f-G-U-C|33.5427|-112.3578|341.5|300" | ./build/phase1/cotParser`
    - run the Phase 2 demo: built in inputs
        - `./build/phase2/cotRouter`

## Layout

- `/core` - main library, the core output of Phase 1; (`cotCore`)
    - Provides all data types and functions: `GeoPoint`, `TelemetryPacket`, `TelemetryParser`, `GeoError`, `ParseError`,
      and `Result`.
    - `GeoPoint` - an always-valid position type w/ a private constructor and a factory creator that validates against
      the rules.
    - `TelemetryPacket` - an always-valid packet type w/ an id, type, position, and stale-out time limit. Also has a
      private constructor and a validating factory creator.
        - There is a lifetime contract built into this data type - inputs are `string_view` meaning the packet must be
          handled before the original buffer dies or changes.
    - `TelemetryParser` - provides the `parse_packet` function to convert the `string_view` into a packet (or relevant
      error).
    - `/tests`: 3 test exes; (`tests_parser`), (`tests_geopoint`), (`tests_alloc`)
        - Verify the parser works as expected, geopoints preserve the "always-valid" goal, the lifetime contracts are
          honored, and that the parser is a zero-allocation/zero-copy pipeline.
- `/phase1` - a `std::cin` demo of the core functionality with parse error handling; (`cotParser`)
    - Example above under "run the Phase 1 demo", details on the format are in `phase1/Phase1.md`.
- `/phase2` - a demo of the routing and handling functionality; (`cotRouter`)
    - `/handlers` - the core output of Phase 2; (`cotHandlers`)
        - `PacketHandler.h` - base class of `Friendly...`/`Hostile...`/`Unknown...`, provides shape and expected
          functionality for handlers
            - Derived handlers all specifically handle one prefix of the simplified CoT message, and handle it in a very
              basic manner but this _could_ be expanded should the need arise.
        - `PacketRouter` - provides inspection and routing functionality
            - Takes in a `TelemetryPacket` and passes it to the correct `PacketHandler` for processing, simulating a cog
              in an actual receive/process pipeline.
            - Owns all handlers via `std::unique_ptr` and is "move-only".
    - `/tests` - the test file for the handlers and router; (`tests_handlers`)
        - Checks virtual and abstract-ness of the Handler classes, and the copy constructability/assignability of the
          Router.
        - Verifies expected output from a variety of sample `cot_type`s that could come from a `TelemetryPacket`, as
          well as with complete packets.
        - Uses spies to ensure expected call-counts that verify the order and acceptance of packets passed to the
          router.
        - Ensures proper ownership, virtual destructor handling, and a set of end-to-end tests from raw line -> handled output.

## AI Disclosure

I used Claude to help me learn C++ with this project with the goal of "it explains a concept, I write the code, it runs
examples and counter-examples". I hand-wrote most of the code in this project with the main exception of `Result.h` as
the template-, variant-, and operator-overloading-heavy code was beyond my current level. Test cases were expanded by
the agent to cover various edge cases using the structures I built. Further, it ran specific counter-examples like mutation
checks where it deliberately broke the code (ex: adding allocations to the parser) to ensure the tests failed when they
should.

This project was double-goaled: learn C++ as well as determine where AI/LLMs sit as coding agents and helpers, so I did
lean heavily on it at times to explain concepts and do rote work. Previous efforts to learn languages (Python a decade
ago) were following online/textbook guides and a lot of search engine use. I wanted to see where this differed, how it
compared time-wise, and if I could come out the other end with the same level of understanding. To this end, I interrogated the
agent for explanations on every concept it brought up.

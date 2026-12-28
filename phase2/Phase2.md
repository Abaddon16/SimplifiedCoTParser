# Phase 2

Tinker project. Building the structure is the exercise, so it will be over-engineered for the project size.

This project builds on Phase 1 by taking the built `TelemetryPacket`s from the parser, and processes them further down
a simulated trivial "handler pipeline" based on their `cot_type`. This could later be expanded to a more complicated
process, but the initial hand-off is sufficient here.

"Handling" is an intentionally trivial/tinker task here - it will output a description/report line based on the handler
type to an output stream (console in the demo) that shows it was handed off correctly, and the string_view lifetime was
managed correctly up to that point as the output data will be correct.

## Goals

- Polymorphism
    - Virtual methods
        - Determine what they are and why they exist
        - Determine how to use and when to use
        - Explore various traps, what causes them, and how to avoid them
- Ownership
    - "Who owns this?"
    - Lifetime handling
        - Determine what this means - Java development doesn't have this concept
        - Determine how to operate in this paradigm
        - Determine why `unique_ptr` works in this case, and be able to explain
    - Explore various traps, what causes them, and how to avoid them

## What's Out of Scope

- `shared_ptr` to simplify the understanding of object lifetime - each object only has one owner here.
- RTTI and `dynamic_cast` - the objects do type-specific work via virtual call vs the caller asking it what type it is.
- Threading - not addressing race conditions in this project.
- `std::variant`/`visit` - the exercise focuses on virtual dispatching and `unique_ptr`.
- Anything else not in the project - this project is intentionally locked down to the specific topics used to ensure
  focus on them. Expanding beyond that risks diluting the learning experience.

## Architecture

- Implement:
    - `PacketHandler` interface that exposes two methods: `accepts(...)` and `handle(...)`
        - `accepts(...)` - returns whether the handler applies
        - `handle(...)` - does the "handling", which is writing a report line to an output stream
            - Method accepts the packet and the output stream as params to keep things flexible
        - A virtual destructor to destroy the handlers through the base type.
    - Concrete handlers
        - Specific: `FriendlyHandler`, `HostileHandler`, Fallback: `UnknownHandler`
            - `UnknownHandler` is guaranteed to accept, and as such the router won't ask
        - Handler must not keep the packet or views after `handle(...)` returns
    - `PacketRouter`
        - Owns the handlers (0+ possible specific + 1 required/guaranteed fallback) via `unique_ptr`
            - Specifically, it is move-only - handlers are "handed-in" at construction via `std::move`
        - Selects which handler accepts the packet type, and returns a "non-owning" reference
            - Specifically loops in order supplied with the fallback used at the end if nothing else accepts
            - Returned references are only valid so long as the router is alive
- General Flow
    - Set up the handlers and the `PacketRouter`
    - Input Text: structure described in `Phase1.md`
    - Parsed by `TelemetryParser#parse_packet(...)` into a `TelemetryPacket`
        - Errored parse handling occurs here
    - `PacketRouter` selects a handler, and returns the reference
    - `PacketHandler` then `handle(...)`s the packet (by outputting to the output stream)

## Tests

Inspect `phase2/tests/tests_handlers.cpp` for specifics - this document will only outline the general shape of the tests and 
what they covered rather than inputs and outputs.

Types of tests covered:
- Compile-time properties of types match the expected values 
- `PacketHandler`
  - Proper handler matching - matches only what it should + the fallback
  - Proper handling of various cases by comparing output vs expected output
- `PacketRouter`
  - Uses spies to track what methods it called to ensure proper ordering, count, etc.
    - Spies are a test-double stand-in for a real object that tracks method calls and fakes behavior with canned answers.
  - Tests the ownership and lifetime of the internal `PacketHandler`s it manages
  - End-to-end tests - from raw string to properly handled output report
    - Example 1:
      - `in: test1|a-f-G-U-C|1|2|3|4`
      - `out: FRIENDLY -> UID: test1, Type: a-f-G-U-C, Pos: (1, 2, 3m), Stale: 4s`
    - Example 2:
      - `in: test2|b-f-G-U-C|1|2|3|4`
      - `out: UNKNOWN -> UID: test2, Type: b-f-G-U-C, Pos: (1, 2, 3m), Stale: 4s`

Things I didn't test:
- Router with a `null` fallback
  - Testing a null-fallback-constructed router required a lot of wiring to test, including a separate process to catch the `abort()`.
  - Moving from a router (`std::move()`) leaves a null fallback, and using the router after the move results in 
  undefined behavior (dereferencing a null). This can't be meaningfully tested, so the UB has been documented: 
  a moved-from router may only be destroyed or assigned to.
- Invalid input reaching the router
  - By design, invalid objects shouldn't reach the router. Any test that proves that would just be testing itself.
  - A failed packet parse returns an error `Result`, and dereferencing that result (`*result`) aborts and complains 
  very loudly about misuse.

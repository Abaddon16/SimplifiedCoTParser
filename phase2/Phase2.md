# Phase 2

Tinker project. Building the structure is the exercise, so it will be over-engineered for the project size.

This project builds on Phase 1 by taking the built `TelemetryPacket`s from the parser, and processes them further down
a simulated trivial "handler pipeline" based on their `cot_type`. This could later be expanded to a more complicated
process, but the initial hand-off is sufficient here.

"Handling" is an intentionally trivial/tinker task here - it will output a description/report line based on the handler
type to an output stream (console in the demo) that shows it was handed off correctly, and the string_view lifetime was
managed correctly up the that point as the output data will be correct.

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

- `shared_ptr` to simplify the understanding of object lifetime, and each object only has one owner here.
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

Banana

### Inputs

Banana

### Outputs

Banana

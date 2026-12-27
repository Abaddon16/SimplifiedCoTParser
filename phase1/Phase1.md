# Phase 1

## Input Specification

Each telemetry packet is a pipe-delimited (`|`) ASCII record containing 6 fields: `UID|TYPE|LAT|LON|HAE|STALE_SEC`

| Field           | Type     | Validation Rules                                            |
|:----------------|:---------|:------------------------------------------------------------|
| **`UID`**       | String   | Non-empty ID string (e.g., `TRACK-01`)                      |
| **`TYPE`**      | String   | Non-empty CoT type string (e.g., `a-f-G-U-C`)               |
| **`LAT`**       | `double` | Latitude in decimal degrees, valid range `[-90.0, 90.0]`    |
| **`LON`**       | `double` | Longitude in decimal degrees, valid range `[-180.0, 180.0]` |
| **`HAE`**       | `double` | Height Above Ellipsoid in meters, valid finite number       |
| **`STALE_SEC`** | `int`    | Stale offset in seconds, valid range `[1, 86400]`           |

## Expected Architecture & Deliverables

### 1. `GeoPoint`

* A type holding lat, lon, and hae (`double`s). Instances are always valid: any consumer must be able to assume
  validity.
* Choose how construction enforces this given the no-exceptions rule.
* Failures must report *why* they failed via their own error enum (not a bare "invalid").
* Validate ranges per the Input Specification.

### 2. `TelemetryPacket`

* A type holding `uid`, `cot_type`, a position (`GeoPoint`), and `stale_sec`.
* Decide what guarantees the packet's rules (Input Specification).
* Define a `ParseError` enum covering the following failure categories: wrong field count, empty field, non-numeric,
  stale out of range, invalid position.

### 3. `TelemetryParser`

* Implement a parser that takes in the `|`-delimited string and either creates the `TelemetryPacket` or returns
  a `ParseError`.
* Implement a small internal helper (e.g., `next_token`) that extracts the next `|`-delimited section of the input
  string.
* Implement helpers to convert the inputs to doubles/integers.
* Enforce exact field count (reject packets w/ count != 6). The parser only converts text to numbers: lat/lon/hae range
  validation belongs to the position type.
* Keep helpers (e.g. `next_token`, numeric conversion) internal to the parser - only the parse function should be
  public.

### 4. `main.cpp` (Test Cases & Expected Output)

Feed the below test inputs into `parse_packet` and format the output. Assure zero-allocations within the parser.

```text
Input 1: "ALPHA-1|a-f-G-U-C|33.5427|-112.3578|341.5|300"
Expected: VALID -> UID: ALPHA-1, Type: a-f-G-U-C, Pos: (33.5427, -112.3578, 341.5m), Stale: 300s

Input 2: "BRAVO-2|a-h-A-M-F|95.0000|-112.0000|1200.0|60"
Expected: INVALID (InvalidPosition)

Input 3: "CHARLIE-3|a-n-S-X|33.50|-112.30abc|10.0|120"
Expected: INVALID (BadNumber)

Input 4: "DELTA-4|a-f-G|33.50|-112.30|10.0"
Expected: INVALID (WrongFieldCount)

Input 5: "ECHO-5|a-f-G|33.50|-112.30|10.0|120|EXTRA"
Expected: INVALID (WrongFieldCount)

Input 6: "|a-f-G|33.50|-112.30|10.0|120"
Expected: INVALID (EmptyField)
```

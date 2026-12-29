# Changelog

## BèvarMéjo: Data and Software [`v26.12.4`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v26.12.2`        |
`pagmo`| `2.20.0`
`EPANET` | `2.3.5` (`beme-v26.02.19`)

**Release Date:** 29 December 2026

Anytown requires an explicit objective configuration and problem formulations don't influence objectives anymore.
Also, can finally use NSGA-III.

### What's New

- **bemelib**
  - Serialise and deserialise `pagmo::nsga3`

### What's Changed

- **bemelib**
  - Anytown configurations must provide a non-empty `objectives` array with at least one objective requiring EPS.
  Entries accept a type string or an object with `type` and `parameters`.
  - Fix UB in `mechanical_reliability_estimator`
  - Pipe closure scenarios and objective
  - `time_reduction` operator for Todini Resilience Index objectives
- **pybeme**
  - Old experiments are reproduced by the migration file adding the explicit objective configuration at this version.

---

## BèvarMéjo: Data and Software [`v26.12.3`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v26.12.2`        |
`pagmo`| `2.20.0`
`EPANET` | `2.3.5` (`beme-v26.02.19`)

**Release Date:** 23 December 2026

Bemelib code performance tracking and refactoring for greater extensibility of 
objectives.

### What's New

- **bemelib**
  - Added `anytown` problem profiling and an example command to use `beme-opt` with `hyperfine`.
  - Allow for custom EPANET mechanical reliability `.inp` file.
  If not specified, the problem defaults to the EPS `.inp` file.
  - Fully reproducible runs controllable with the previously ignored key `seed` in `population` of `bemeopt__` configuration files.

### What's Changed

- **bemelib**
  - Objective functions are now classes and the `anytown::Problem` keeps a vector of pointers to them, so that they can be built programmatically.
  - The keys `"n_ds_failed_sol"` and `"n_ds_unsati_sols"` are ignored when defined in the anytown parameters, as they now are parameters of the "Tiered objective functions".
  - Anytown experiments with objective function `Todini Resilience Index Pressure Adjusted` return a different metric when the Todini Ir is equal to `0.0`.
  Before, the objective returned the sum of all pressure deficits, ignoring the duration of such deficits (unit `m`).
  Now, the objective does account for duration, thus the unit is `m s` (meter-seconds).

---

## BèvarMéjo: Data and Software [`v26.12.2`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v26.12.2`        |
`pagmo`| `2.20.0`
`EPANET` | `2.3.5` (`beme-v26.02.19`)

**Release Date:** 15 December 2026

Bemelib code cleanups ahead of new implementations.

### What's New

- **testing**
  - `test-bemelib.py` runs simulator objects in parallel using a thread pool.

### What's Changed

- **bemelib**
  - Several fixes/refactors to improve code quality, like:
    - `#ifndef` guards and no more `#pragma once`
    - `BEME_OUT_STYLE` flag public definition
    - `beme_throw` and `beme_throw_if` always require `;` 
    - Unhandeld case in Enums warns 
    - Anytown's cost function is now external like all others functions
    - No more protected data members (at least in problems)
    - Renamed all variables containing double underscores (as I just discovered
      that they are always reserved for implementation not only when leading
      the variable name).
  - Fixes
    - Typos in error message of locate file
    - `expand_if_filepath` for loading JSON object from file was not expanding
  - Default value of velocity constraint is "infinity", meaning it is 
    deactivated and user must specify it to activate it. Before, 
    `anytown::{mixed,rehab}::f{4,5,6}` and `anytown::operations::f2` had default
    value 2.0, and `anytown::systol::*` had default value 1.5.
 
---

## BèvarMéjo: Data and Software [`v26.12.1`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v26.12.1`        |
`pagmo`| `2.20.0`
`EPANET` | `2.3.5` (`beme-v26.02.19`)

**Release Date:** 10 December 2026

Merged `anytown_systol` problem formulation in `anytown` and support version
conversions.

### What's New

- **pybeme**
  - Supports conversion of saved experiments between the old and new Anytown 
  layouts.
  - Improved saving of simulator objects.

- **testing**
  - Created `test-bemelib.py` script to test `x`% of a given experiment folder 
    using a given build directory at a different version.

### What's Changed

- **bemelib**
  - Merged the `anytown_systol25` problem into `anytown`.
    - The standalone `anytown_systol25` problem is no longer available. Its
      formulations can now be accessed as
      `anytown::systol25::<formulation>`, consistent with other `anytown`
      formulations.
    - Renamed problem parameter keys:
        - `anytown_systol25`:
            - `anytown_eps_inp` -> `eps_inp`
            - `anytown_fireflow_inp` -> `fireflow_inp` (optional)
        - `anytown`:
            - `at_inp` -> `eps_inp`
            - `at_subnets` -> `eps_subnetworks` (optional)
- Reordered the decision vector for mixed `anytown` problems.
    - Tank variables now precede operation variables, which are at the end of
      the vector, matching the `anytown::systol` formulation.
    - The migration rearranges the vector according to the mixed problem's
      `anytown` sub-formulation (`f1`, `f2`, etc.).

---

## BèvarMéjo: Data and Software [`v26.12.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v26.12.0`        |
`pagmo`| `2.20.0`
`EPANET` | `2.3.5` (`beme-v26.02.19`)

**Release Date:** 3 December 2026

Continued the build/repository reorganization, stopped older-version emulation,
and dependencies upgrade.

### What's Changed

- **bemelib**
  - Pagmo upgraded from `2.19.1` to `2.20.0`
  - EPANET upgraded from `2.3.3` to `2.3.5`.
  - Older library versions are no longer emulated.
- **pybeme**
  - Updated the supported Python version from 3.12 to 3.14 alongside the
    Pagmo 2.20.0 upgrade.

---

## BèvarMéjo: Data and Software [`v26.11.00`](DOILINK)

> `post1` (9 December 2026) minor fixes for backward compatibility of bootstrap 
> script

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.12.0`        |
`pagmo`| `2.19.1`
`EPANET` | `2.3.3` (`beme-v25.09.30`)

**Release Date:** 10 November 2026

Freeze of the latest release tagged as supporting emulation of older library 
versions and some more build reorganisation.

### What's New

- **repository**
  - Created releases artifacts: `beme-sim` and `beme-opt` in `bin` and 
  `epanet.dylib` in `lib`. For both, normal and `quiet`variation only on 
  macos-arm64.
- **bemelib**
  - Created `install-bemelib.sh` script to create release artifacts
  - Use `vcpkg` in manifest mode

---

## BèvarMéjo: Data and Software [`v26.01.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.12.0`        |
`pagmo`| `2.19.1`
`EPANET` | `2.3.3` (`beme-v25.09.30`)

**Release Date:** 1st January 2026

Empty release.

---

## BèvarMéjo: Data and Software [`v25.12.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.12.0`        |
`pagmo`| `2.19.1`
`EPANET` | `2.3.3` (`beme-v25.09.30`)

**Release Date:** 31 December 2025

Build and repository reorganization and updated dependencies.

### What's Changed

- **repository**
  - LICENSE, Zenodo, bootstrap script, etc.
- **bemelib** 
  - Library structure 
  - Build system and bootstrap script with reproducibility of precvious versions
  - Pagmo upgraded from `2.19.0` to `2.19.1`.
  - EPANET upgraded from `beme-v24.12.21` to `2.3.3` (`beme-v25.09.30`)
- **pybeme**
  - Use `pyproject.toml` and `uv`

---

## BèvarMéjo: Data and Software [`v25.06.02`](DOILINK)

> `systol-2025` (29 September 2025) version release for the SysTol 2025 
> conference in Cyprus.

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 22 July 2025

New formulation for the anytown-systol problem with all reliability perspective 
in a many-objective setup and python library can load from incomplete 
experiments.

### What's New

- **bemelib**
  - Added formulation `all_rel` to the `anytown_systol` problem.  
Many-objective problem with cost and all three reliability perspectives.
- **pybeme**
  - Added support for uploading and managing incomplete experiments.

---

## BèvarMéjo: Data and Software [`v25.06.01`](DOILINK)

> `ccwi-2025` (2 September 2025) version release for the CCWI 2025 conference 
> in UK.

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 22 July 2025

New formulation for the anytown problem with operations and other features and 
fixes.

### What's New

- **bemelib**
  - Added formulation `operations::f2` to the `anytown` problem.  
Same problem as `operations::f1` but with different reliability objective 
function.
- **pybeme**
  - Added scripting functions to reoptimise a design problem operations.

---

## BèvarMéjo: Data and Software [`v25.06.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 1 July 2025

New formulation for tanks in Anytown problem which results in new Anytown 
problem formulation, too.

### What's New

- **bemelib**
  - Added formulation `LocVolRisDiamH2DRatio` for `anytown` problem.  
  - Added formulations `rehab::f6` and `mixed::f6` to `anytown` problem.

---

## BèvarMéjo: Data and Software [`v25.05.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 5 June 2025

New anytown systol problem with three formulations.

### What's New

- **bemelib**
  - Added problem `anytown_systol` problem.  
Specialisation of problem `anytown` testing three different reliabilities.

---

## BèvarMéjo: Data and Software [`v25.04.01`](DOILINK)

> `egu-2025` (6 June 2025) version release after the EGU 2025 conference 
> in Austria.

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 10 April 2025

Fixes serialisation out of experiments files. Results have been adjusted 
manually.

### What's New

- **bemelib**
  - Fixed serialisation of problem `anytown`: missing `pump_group_operations` 
  and `max_velocity`

---

## BèvarMéjo: Data and Software [`v25.04.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 10 April 2025

New formulation for tanks in Anytown problem which results in new Anytown 
problem formulation, too.

### What's New

- **bemelib**
  - Added formulation `FarmaniEtAl2005` for tank decision variables of `anytown`
  problem.  
  - Added formulations `rehab::f5` and `mixed::f5` to `anytown` problem.

---

## BèvarMéjo: Data and Software [`v25.03.05`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 20 March 2025

Two hotfixs on unpublished versions (`v25.03.04` and `v25.03.03`). New default 
value for pipe velocity maximum constraint which results in new Anytown 
formulation (`v25.03.03`).

### What's changed

- **bemelib**
  - New default value for max pipe velocity constraint 
  (`m__max_velocity__m_per_s`) at 2.0 m/s instead of being deactivated.
  - Added formulation `rehab::f4` and `mixed::f4` to `anytown` problem. These
  do not override the max pipe velocity constraint, while `rehab::f3` and 
  `mixed::f3` deactivate the constraint by setting its max to inifinity.

**Note**: Unpublished and unexperimented versions versions (`v25.03.04` and 
`v25.03.03`).

---

## BèvarMéjo: Data and Software [`v25.03.02`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** 14 March 2025

New formulation for reliability objective function in Anytown problem which
results in new Anytown problem formulation, too.

### What's changed

- **bemelib**
  - Added formulation `TodRelIdxHierarchical` for reliability objective function
  of `anytown` problem.  
  - Added formulation `rehab::f3` and `mixed::f3` to `anytown` problem.

**Note**: Unpublished and unexperimented versions versions (`v25.03.01` and 
`v25.03.00`).

---

## BèvarMéjo: Data and Software [`v25.02.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v25.02.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.12.21`

**Release Date:** February 2025

Upgraded to EPANET version at December 24, 2024, resolving a critical bug 
affecting tank calculations.

### What's Changed

- **bemelib**
  - Upgraded the `EPANET` dependency from `beme-v24.6.18` to `beme-v24.12.21`.

---

## BèvarMéjo: Data and Software [`v24.12.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.12.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.6.18`

**Release Date:** December 2024

Reversed riser pipe direction logic, affecting solver initial conditions and 
producing different computational results.

### What's changed

- **bemelib**
  - Reversed the direction of installed tanks' risers.

---

## BèvarMéjo: Data and Software [`v24.11.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.11.0`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.6.18`

**Release Date:** November 2024

Fixed incorrect validation check for invalid solutions when using EPANET in 
Demand Driven Analysis (DDA) mode.

### What's changed

- **bemelib**
  - Fixed incorrect validation check for invalid solutions when using EPANET in 
  Demand Driven Analysis (DDA) mode

---

## BèvarMéjo: Data and Software [`v24.10.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.06.1`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.6.18`

**Release Date:** October 2024

New formulation for existing pipes in Anytown problem which results in a new 
Anytown problem formulation, too.

### What's New

- **bemelib**
  - Added formulation `ExistingPipesFormulation::Combined` in `anytown` problem.  
  - Added formulations `rehab::f2` and `mixed::f2` in `anytown` problem.

### What's no longer there

- **bemelib**
  - Removed formulation `twoph::f1`.

---

## BèvarMéjo: Data and Software [`v24.06.01`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.06.1`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.6.18`

**Release Date:** June 2024

Fixed a bug with when calculating the integral of the reliability metric and
changed problem parameters keys in configuration file. Also, different default
values.

### What's changed

- **bemelib**
  - Fixed a bug with when calculating the integral of the reliability metric.
  - Removed alternative `AliasedKey`s
      - `"Type", "Name"` -> `"Type"` (for pagmo containers serialisation)
      - `"nsga2"` -> `"pagmo::nsga2"`
      - `"WDS inp", "AT inp"` -> `"AT inp"`
      - `"WDS UDEGs", "AT subnets"` -> `"AT subnets"`
      - `"Tank costs", "Tank options"` -> `"Tank options"`
      - `"Operations", "Pump group operations"` -> `"Pump group operations"`
  - Aligned `pagmo::nsga2` algorithm's default values with the `pagmo` library.

---

## BèvarMéjo: Data and Software [`v24.06.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.04.1`        |
`pagmo`| `2.19.0`
`EPANET` | `beme-v24.6.18`

**Release Date:** June 2024

Freeze of version for some experiments that were run. Possibly some feature to 
run these tests. Most likely an EPANET version update too, but the info got lost
as I was not using git submodules.

---

## BèvarMéjo: Data and Software [`v24.04.01`](DOILINK)

> `wdsa-ccwi-2024` (3 April 2024) version release ahead of WDSA/CCWI 2024
> conference in Italy.

**Dependency** | Version |
--- | ---
| Compatible from             | `v24.04.1`        |
`pagmo`| `2.19.0`
`EPANET` | unkown, but compatible with `beme-v24.6.18`

**Release Date:** April 2024

Fixed a bug for which some time steps of the EPANET simulations were being
  skipped.

### What's changed

- **bemelib**
  - Fixed a bug for which some time steps of the EPANET simulations were being
  skipped.

---

## BèvarMéjo: Data and Software [`v24.04.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v23.06.0`        |
`pagmo`| `2.19.0`
`EPANET` | unkown, but compatible with `beme-v24.6.18`

**Release Date:** April 2024

Freeze of version for some experiments that were run. Possibly some feature to 
run these tests.

---

## BèvarMéjo: Data and Software [`v24.01.00`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v23.06.0`        |
`pagmo`| `2.19.0`
`EPANET` | unkown, but compatible with `beme-v24.6.18`

**Release Date:** January 2024

Freeze of version for some experiments that were run. Possibly some feature to 
run these tests. Most likely the anytown problem itself and the saving of the 
data. Also should have converted from `pugixml` to `nlhomman json`.

---

## BèvarMéjo: Data and Software [`v23.06.18`](DOILINK)

**Dependency** | Version |
--- | ---
| Compatible from             | `v23.06.0`        |
`pagmo`| `2.19.0`
`EPANET` | unkown, but compatible with `beme-v24.6.18`

**Release Date:** April 2024

Start of the project.


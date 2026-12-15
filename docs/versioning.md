Versions follow the format `vyy.MM.x`:

- `v` marks a version.
- `yy` is the two-digit year.
- `MM` is the two-digit month.
- `x` is the release number within that month.

For example, `v26.12.2` is a release from December 2026. A release associated
with a conference or event may include the suffix
`-<conference-name-YYYY>`.

The current `bemelib` version is declared in
[`bemelib/vcpkg.json`](../bemelib/vcpkg.json) and read by the CMake
configuration.
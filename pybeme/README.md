# Pybeme

Pybeme is a Python interface for bemelib that enables programmatic access to water distribution system optimizations and simulations, with built-in tools for result analysis and visualization.

## Converting simulator versions

`simulator.set_version("v26.12.1")` converts a simulator in place and returns it.
Only versions in the reviewed migration history are accepted; the latest known
version is maintained in the migration dispatcher. Conversion does not modify
the original experiment file.

For a migration marked `RESULTS_CHANGE = True`, conversion warns that results
may differ and clears the stored fitness vector. Use `silence=True` to suppress
warnings, or `keep_fv=True` to retain the vector for comparison. All existing
migrations are currently marked `False` pending review, so they do not warn or
clear fitness vectors.

Each version module links to its predecessor with a relative import of
`VERSION as PREVIOUS_BC`. The dispatcher keeps the ordered registry, constructing
each entry with `Migration.from_module(module)`.
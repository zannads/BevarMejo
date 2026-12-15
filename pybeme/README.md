# Pybeme

Pybeme is a Python interface for bemelib that enables programmatic access to water distribution system optimizations and simulations, with built-in tools for result analysis and visualization.

## Timing experiment loading

The `pybeme.experiment:main` entry point accepts one experiment folder (or a
folder containing experiment folders). It only loads the experiments, without
printing or processing results. Loading errors propagate and produce a nonzero
exit status.

```sh
time python -m pybeme.experiment /path/to/experiments
```

## Converting simulator versions

`simulator.set_version("v26.12.1")` converts a simulator in place and returns it.
Only versions in the reviewed migration history are accepted; the current
library version is also the latest. Conversion does not modify
the original experiment file.

For a migration marked `RESULTS_CHANGE = True`, conversion warns that results
may differ and clears the stored fitness vector. Use `silence=True` to suppress
warnings, or `keep_fv=True` to retain the vector for comparison.

Each version module links to its predecessor with a relative import of
`VERSION as PREVIOUS_BC`. The dispatcher keeps the ordered registry, constructing
each entry with `Migration.from_module(module)`.
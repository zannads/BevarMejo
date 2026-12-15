## How to Update Libraries

### EPANET

1. Pull the latest `master` inside the [git submodule](../bemelib/extern/EPANET/) and tag it `beme-EN_vYY.MM.DD`.
2. Rebase or cherry-pick `beme/en-quiet` onto that commit, then tag the result `beme-EN_vYY.MM.DD-quiet`.
3. Update `BEME_EN_VERSION_INT` in [ValidVersionConfig.cmake](../bemelib/cmake/ValidVersionConfig.cmake).
4. Set the second argument to `configure_EPANET` to the new tag in [bootstrap-bemelib.sh](../scripts/bootstrap-bemelib.sh).
5. Commit the update.

### Pagmo

Update the vcpkg baseline in [vcpkg.json](../bemelib/vcpkg.json).

### BeMeLib

1. Update `version` in [vcpkg.json](../bemelib/vcpkg.json).
2. From `pybeme/`, run `uv version {version}` to update [pyproject.toml](../pybeme/pyproject.toml).
3. Review and update the version-validation and compatibility guards in [ValidVersionConfig.cmake](../bemelib/cmake/ValidVersionConfig.cmake).
4. Add the new version to the `pybeme` migration history. Link the migration
   to its predecessor and implement any required upgrade or downgrade for
   breaking changes to saved simulator data. Register it in the dispatcher
   and add or update focused migration tests. Review whether the change affects
   results and update `RESULTS_CHANGE` and its warning message accordingly.
5. Add a release entry to the [changelog](../changelog.md), including dependency
   changes and any breaking changes.
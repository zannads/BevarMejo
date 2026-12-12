import json
import sys

import pandas as pd
import pytest

import pybeme.experiment as experiment_module
from pybeme.experiment import Experiment


def test_ids_preserve_unsigned_64_bit_values(tmp_path):
    output = tmp_path / "output"
    output.mkdir()
    experiment_file = output / "bemeexp__example.json"
    island_file = output / "island__example.json"
    ids = [0, 2**63 - 1, 2**63, 2**64 - 1]

    experiment_file.write_text(json.dumps({
        "archipelago": {"islands": [island_file.name]},
    }))
    island_file.write_text(json.dumps({
        "generations": [{
            "current_time": "2026-01-01",
            "individuals": [{"id": value} for value in ids],
        }],
    }))

    experiment = Experiment(str(experiment_file))
    result = experiment.ids

    assert result.dtype == pd.Series([], dtype="uint64").dtype
    assert result.tolist() == ids
    assert result.index.names == ["island", "generation", "individual"]
    assert result.loc[("example", 0, 3)] == ids[3]
    assert experiment.ids is result


def test_cli_loads_requested_folder(monkeypatch, tmp_path, capsys):
    loaded_folders = []
    monkeypatch.setattr(sys, "argv", ["load-experiments", str(tmp_path)])
    monkeypatch.setattr(experiment_module, "load_experiments", loaded_folders.append)

    experiment_module.main()

    assert loaded_folders == [tmp_path]
    assert capsys.readouterr().out == ""


def test_cli_propagates_loading_error(monkeypatch, tmp_path):
    missing_folder = tmp_path / "missing"
    monkeypatch.setattr(sys, "argv", ["load-experiments", str(missing_folder)])

    with pytest.raises(FileNotFoundError):
        experiment_module.main()

try:
    from importlib.metadata import version
    __version__ = version("pybeme")
except Exception:
    __version__ = "unknown"
    
from .simulator import Simulator
from .experiment import Experiment, load_experiments
from ._config import set_beme_project_path, get_beme_project_path, set_use_quiet_builds, get_use_quiet_builds

__all__ = [
    'Simulator',
    'Experiment',
    'load_experiments',
    'set_beme_project_path',
    'get_beme_project_path',
    'set_use_quiet_builds',
    'get_use_quiet_builds',
]
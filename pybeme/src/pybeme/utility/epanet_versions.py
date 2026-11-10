from packaging import version
V = version.Version

def get_owa_epanet_version(beme_epanet_version: str | V):
    if isinstance(beme_epanet_version, str):
        v = version.parse(beme_epanet_version)
    else:
        v = beme_epanet_version

    if v < V("25.7.17"):
        return 2.2
    else:
        return 2.3
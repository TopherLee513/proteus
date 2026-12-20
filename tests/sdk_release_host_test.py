import importlib.util
import json
import sys

script_path, fixture_path = sys.argv[1:]
spec = importlib.util.spec_from_file_location("sdk_engine", script_path)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
with open(fixture_path, encoding="utf-8") as fixture:
    releases = json.load(fixture)

linux = module.select(releases, "x86_64", "Linux")
assert linux[0].endswith("pspdev-ubuntu-latest-x86_64.tar.gz"), linux
assert linux[1] == "a" * 64, linux

macos = module.select(releases, "arm64", "Darwin")
assert macos[0].endswith("pspdev-macos-latest-arm64.tar.gz"), macos
assert macos[1] == "d" * 64, macos

try:
    module.select(releases, "x86_64", "Windows")
except ValueError as error:
    assert "WSL" in str(error), error
else:
    raise AssertionError("Native Windows selection should direct users to WSL")

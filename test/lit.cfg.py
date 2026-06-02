import os

import lit.formats
from lit.llvm import llvm_config
from lit.llvm.subst import ToolSubst

config.name = "ignis"
config.test_format = lit.formats.ShTest(not llvm_config.use_lit_shell)
config.suffixes = [".mlir", ".ig"]
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = os.path.join(config.ignis_obj_root, "test")

config.substitutions.append(("%runtime", config.runtime_source))

llvm_config.use_default_substitutions()

tool_dirs = [config.ignis_tools_dir, config.llvm_tools_dir]
tools = [
    ToolSubst("ignis", unresolved="fatal"),
    ToolSubst("ignis-opt", unresolved="fatal"),
    ToolSubst("ignis-translate", unresolved="fatal"),
    "FileCheck",
    "count",
    "not",
]
llvm_config.add_tool_substitutions(tools, tool_dirs)

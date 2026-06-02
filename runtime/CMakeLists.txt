# The runtime is compiled both as a static library (for tooling) and is also
# emitted on the fly by the driver for AOT builds, so installations never need
# the source tree present.
add_library(ignis_runtime STATIC ignis_runtime.c)
set_target_properties(ignis_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)

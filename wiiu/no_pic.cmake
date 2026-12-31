# elf2rpl rejects position independent code, and some projects force it on: make the flag empty.
set(CMAKE_C_COMPILE_OPTIONS_PIC "")
set(CMAKE_CXX_COMPILE_OPTIONS_PIC "")
set(CMAKE_C_COMPILE_OPTIONS_PIE "")
set(CMAKE_CXX_COMPILE_OPTIONS_PIE "")
# Cemu treats a conditional trap (tweq, which GCC emits for the shared_ptr overflow check) as an
# unconditional one and hangs. Branch around the trap instead; the console handles both.
add_compile_options(-fno-if-conversion -fno-if-conversion2)

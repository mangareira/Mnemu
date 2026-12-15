Import("env")

env.Append(LINKFLAGS=["-flto", "-fuse-linker-plugin", "-O3"])

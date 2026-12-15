Import("env", "projenv")

SDL_ROOT = "C:/msys64/ucrt64"
PROGRAM = "$BUILD_DIR/${PROGNAME}${PROGSUFFIX}"

for e in (env, projenv):
    e.Append(CPPPATH=[SDL_ROOT + "/include/SDL2"])

env.Append(
    LIBPATH=[SDL_ROOT + "/lib"],
    LINKFLAGS=["-static", "-mconsole"],
    LIBS=[
        "mingw32", "SDL2main", "SDL2",
        "m", "dinput8", "dxguid", "dxerr8", "user32", "gdi32", "winmm",
        "imm32", "ole32", "oleaut32", "shell32", "setupapi", "version", "uuid",
    ],
)

env.AddCustomTarget(
    name="play",
    dependencies=PROGRAM,
    actions='"%s"' % PROGRAM,
    title="Play",
    description="Roda o emulador no PC com o jogo padrao",
)
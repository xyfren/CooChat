[settings]
arch=x86_64
build_type=Release
compiler=gcc
compiler.cppstd=gnu23
compiler.libcxx=libstdc++11
compiler.version=13
os=Linux

[conf]
tools.build:compiler_executables={"c":"/usr/bin/gcc-13","cpp":"/usr/bin/g++-13"}
tools.cmake.cmaketoolchain:generator=Ninja
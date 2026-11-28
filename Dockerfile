FROM ubuntu:26.04 AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config \
        python3-venv ca-certificates git perl \
    && rm -rf /var/lib/apt/lists/* \
    && python3 -m venv /opt/conan \
    && /opt/conan/bin/pip install --no-cache-dir conan==2.34.0

ENV PATH="/opt/conan/bin:${PATH}"
WORKDIR /src

COPY CMakeLists.txt conanfile.txt ./
RUN conan profile detect && conan install . --build=missing \
    -s build_type=Release -s compiler.cppstd=23 \
    -o '*:shared=False' -c tools.build:jobs=2 \
    -c tools.cmake.cmaketoolchain:generator=Ninja

COPY . .
RUN cmake --preset conan-release -DBUILD_TESTING=OFF \
    && cmake --build --preset conan-release -j2

FROM ubuntu:26.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends libstdc++6 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --user-group coochat \
    && install -d -o coochat -g coochat /app/uploads \
    && install -d /app/public

WORKDIR /app
COPY --from=build /src/build/Release/coochat ./

USER coochat
EXPOSE 8080
CMD ["/app/coochat"]
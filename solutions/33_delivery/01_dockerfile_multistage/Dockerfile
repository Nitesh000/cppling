# dockerfile_multistage: solution

# ---- Stage 1: everything that is needed to BUILD ----
# A fixed version makes the build repeatable. Even stricter is the digest
# (gcc:14.2@sha256:...), which can never point to something else.
FROM gcc:14.2-bookworm AS build
WORKDIR /app

# The slow part that rarely changes comes first and stays in the cache.
RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake ninja-build \
    && rm -rf /var/lib/apt/lists/*

# Copy by name instead of `COPY . .`, so that .git, build folders and local .env
# files don't get in. A .dockerignore file helps as well.
COPY CMakeLists.txt ./
COPY src ./src
# -static-libstdc++: this gcc is newer than the C++ library of the small image.
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
    && cmake --build build

# ---- Stage 2: only what is needed to RUN ----
# No compiler, no source, fewer programs for an attacker, and quick to load.
# Even smaller: gcr.io/distroless/cc, or `scratch` for a fully static program.
FROM debian:bookworm-slim
COPY --from=build /app/build/server /usr/local/bin/server

# A numeric id also works with Kubernetes' runAsNonRoot check.
USER 10001:10001
EXPOSE 8080

# The JSON form: the server itself is process 1, and gets SIGTERM directly.
# Passwords come at run time, as environment variables or mounted files.
ENTRYPOINT ["/usr/local/bin/server", "--port", "8080"]

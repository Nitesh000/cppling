# dockerfile_multistage: From 1.4 GB to a few MB
#
# A container image holds your program and everything it needs to run. A
# Dockerfile is the recipe. Each instruction adds a LAYER, and Docker keeps every
# layer in a cache. If one changes, all layers after it are built again.
#
# The recipe below works. But the image contains a compiler, the source code and
# a password, it runs as root, and each small change of the code installs
# everything again. A MULTI-STAGE build has several FROM lines. Only the last
# stage becomes the image, and it copies what it needs from the others:
#
#     FROM node:22 AS assets
#     RUN npm run build
#
#     FROM nginx:1.27
#     COPY --from=assets /app/dist /usr/share/nginx/html
#
# YOUR TASK: rewrite the recipe. The tests read this file, you don't need Docker.
#   1. two stages. The first has a name and builds the program. The last starts
#      from debian:bookworm-slim, or another small image without a compiler
#   2. every base image has a fixed version, no "latest"
#   3. the last stage copies only the finished program from the first stage,
#      nothing from your computer
#   4. install the packages before you copy the source code, and copy src as the
#      last thing before the build. So a change in src doesn't install them again
#   5. `apt-get update` and `apt-get install` belong in one RUN. Otherwise the cache
#      keeps an old list of packages. In the same RUN, use
#      --no-install-recommends and delete /var/lib/apt/lists/*
#   6. build with -DCMAKE_BUILD_TYPE=Release
#   7. no secrets: whatever is in a layer can be read by everybody who has the
#      image, also if a later layer deletes it
#   8. the last stage has a USER that isn't root
#   9. ENTRYPOINT in the JSON form: ["program", "argument"]. The other form starts a
#      shell, which doesn't pass SIGTERM on: no graceful shutdown
#
# Check it:  ./cppling check dockerfile_multistage
# Stuck?     ./cppling hint dockerfile_multistage

FROM gcc:latest
WORKDIR /app
COPY . .
ENV DB_PASSWORD=hunter2
RUN apt-get update
RUN apt-get install -y cmake ninja-build
RUN cmake -S . -B build -G Ninja
RUN cmake --build build
EXPOSE 8080
ENTRYPOINT ./build/server --port 8080

FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake ninja-build g++ liblua5.4-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr && \
    cmake --build build/release && \
    DESTDIR=/stage cmake --install build/release --component runtime && \
    DESTDIR=/stage cmake --install build/release --component cli

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends liblua5.4-0 libstdc++6 && \
    rm -rf /var/lib/apt/lists/*
COPY --from=build /stage/ /
ENTRYPOINT ["/usr/bin/hexametric-cli"]

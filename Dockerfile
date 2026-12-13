FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    git \
    libpq-dev \
    libpqxx-dev \
    libasio-dev \
    ninja-build \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY CMakeLists.txt /app/
COPY include /app/include
COPY src /app/src
COPY frontend /app/frontend

RUN cmake -S /app -B /app/build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /app/build --parallel

EXPOSE 8080

CMD ["/app/build/library_api"]

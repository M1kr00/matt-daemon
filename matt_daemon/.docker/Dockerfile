FROM debian:trixie

RUN apt-get update && apt-get install -y --no-install-recommends \
    iproute2 \
    tcpdump \
    netcat-traditional \
    cmake make gdb valgrind \
    openssl \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /MD


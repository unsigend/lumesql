# Linux build and test environment. Used by `make docker`, `make docker-test` and CI.
# Built from stdin, without a build context: the repo is mounted at run time.
FROM ubuntu:24.04

ARG UID=1000
ARG GID=1000

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential clang libclang-rt-18-dev \
        gdb valgrind python3 bear git ca-certificates \
    && rm -rf /var/lib/apt/lists/*

RUN userdel -r ubuntu 2>/dev/null || true \
    && groupadd -o -g $GID lumesql \
    && useradd -o -m -u $UID -g $GID -s /bin/bash lumesql

USER lumesql
WORKDIR /lumesql
CMD ["bash"]

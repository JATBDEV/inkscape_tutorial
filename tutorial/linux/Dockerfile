# Tutorial Mode in a container. Works on Intel (amd64) and ARM (arm64, e.g. Oracle Cloud Ampere).
#   docker build -f tutorial/linux/Dockerfile -t tmr-tutorial .
#   docker run --rm tmr-tutorial tutorial/linux/selftest.sh     (headless lesson playthrough)
FROM ubuntu:24.04
COPY tutorial/linux/install-deps.sh /tmp/install-deps.sh
RUN /tmp/install-deps.sh && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . /src
RUN tutorial/linux/build.sh && rm -rf build-linux/src build-linux/lib/*.a
CMD ["tutorial/linux/selftest.sh"]

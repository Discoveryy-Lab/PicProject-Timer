FROM ubuntu:22.04 AS builder

ARG PK2CMD_COMMIT=eed1967aaf62d80697ebc263044f770259b5f3a2
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates git build-essential libusb-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /source
RUN git init \
    && git remote add origin https://github.com/cjacker/pk2cmd-minus.git \
    && git fetch --depth 1 origin "${PK2CMD_COMMIT}" \
    && git checkout --detach FETCH_HEAD \
    && make -C pk2cmd/pk2cmd linux

FROM ubuntu:22.04
RUN apt-get update \
    && apt-get install -y --no-install-recommends libusb-0.1-4 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /source/pk2cmd/pk2cmd/pk2cmd /usr/local/bin/pk2cmd
COPY --from=builder /source/pk2cmd/pk2cmd/PK2DeviceFile.dat /usr/share/pk2/PK2DeviceFile.dat
COPY --from=builder /source/ReadMe.txt /usr/share/doc/pk2cmd/ReadMe.txt
COPY --from=builder /source/pk2cmd/pk2cmd/cmd_app.cpp /usr/share/doc/pk2cmd/upstream-license-and-source.cpp
LABEL org.opencontainers.image.title="PicTimer PICkit 2 uploader" \
      org.opencontainers.image.source="https://github.com/cjacker/pk2cmd-minus" \
      org.opencontainers.image.revision="eed1967aaf62d80697ebc263044f770259b5f3a2"
WORKDIR /work
ENTRYPOINT ["pk2cmd", "-B/usr/share/pk2"]
CMD ["-?"]

FROM ubuntu:22.04 AS download
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates curl xz-utils unzip \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /downloads
RUN curl -fL --retry 3 \
      https://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/SoftwareTools/xc8-v4.00-full-install-linux-x64.tar.xz \
      -o xc8.tar.xz \
    && echo 'a24104a8f1fa3dcd2e18d8e42c08485a6c26d5789960ed8bcc7e6bdc2c6b46c6  xc8.tar.xz' | sha256sum -c - \
    && mkdir /opt/xc8 \
    && tar -xJf xc8.tar.xz -C /opt/xc8 --strip-components=1
RUN curl -fL --retry 3 \
      https://packs.download.microchip.com/Microchip.PIC16Fxxx_DFP.1.9.176.atpack \
      -o pic16.atpack \
    && echo 'c5c3ce16f908635a6858fc128494b82ae9aa61b7f5ab932a12843bbdfa8f8f62  pic16.atpack' | sha256sum -c - \
    && mkdir /opt/dfp \
    && unzip -q pic16.atpack -d /opt/dfp

FROM ubuntu:22.04
COPY --from=download /opt/xc8 /opt/xc8
COPY --from=download /opt/dfp /opt/dfp
LABEL org.opencontainers.image.title="PicTimer XC8 Linux compiler" \
      org.opencontainers.image.version="XC8 4.00; PIC16Fxxx DFP 1.9.176"
WORKDIR /build
ENTRYPOINT ["/opt/xc8/bin/xc8-cc"]
CMD ["--version"]

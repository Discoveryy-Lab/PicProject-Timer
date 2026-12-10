FROM python:3.12-slim
ARG PICPRO_COMMIT=4b835b409983481c8c3dd2e0c813ba3303f02c41
ADD https://codeload.github.com/Salamek/picpro/tar.gz/${PICPRO_COMMIT} /tmp/picpro.tar.gz
RUN python -m pip install --no-cache-dir /tmp/picpro.tar.gz \
    && rm /tmp/picpro.tar.gz
COPY run.py /app/run.py
LABEL org.opencontainers.image.title="PicTimer K150 ZIF programmer" \
      org.opencontainers.image.revision="4b835b409983481c8c3dd2e0c813ba3303f02c41"
WORKDIR /work
ENTRYPOINT ["python", "-u", "/app/run.py"]
CMD ["--help"]

FROM debian:trixie

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    bash \
    ca-certificates \
    cpio \
    curl \
    debootstrap \
    dosfstools \
    file \
    gnupg \
    grub-common \
    grub-efi-amd64-bin \
    grub-efi-ia32-bin \
    grub-pc-bin \
    grub2-common \
    gzip \
    make \
    mingw-w64 \
    mtools \
    procps \
    python3 \
    rsync \
    squashfs-tools \
    unzip \
    wget \
    xorriso \
    xz-utils \
    7zip \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
CMD ["/bin/bash"]

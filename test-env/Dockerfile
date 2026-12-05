# Test environment for onedrive_tray: a Linux desktop with a system tray,
# reachable from a web browser (noVNC), with Qt 5 and Qt 6 toolchains.
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates curl gnupg locales tzdata \
        cmake ninja-build g++ git \
        qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl-dev \
        qtbase5-dev libqt5svg5-dev qttools5-dev qttools5-dev-tools \
        xvfb x11vnc novnc websockify openbox stalonetray xterm xfonts-base xdotool x11-utils imagemagick \
        dbus-x11 xdg-utils pcmanfm fonts-dejavu-core \
    && sed -i 's/^# *\(en_US.UTF-8\|pt_BR.UTF-8\|fr_FR.UTF-8\|de_DE.UTF-8\|es_ES.UTF-8\|it_IT.UTF-8\|nl_NL.UTF-8\|cs_CZ.UTF-8\)/\1/' /etc/locale.gen \
    && locale-gen \
    && rm -rf /var/lib/apt/lists/*

# Real abraunegg onedrive client. The distribution package is old, so the
# up-to-date build from the openSUSE Build Service (the source recommended by
# the onedrive project) is preferred, with the Ubuntu package as a fallback.
ARG OBS_REPO=https://download.opensuse.org/repositories/home:/npreining:/debian-ubuntu-onedrive/xUbuntu_24.04
RUN set -e; \
    if curl -fsSL --max-time 30 "$OBS_REPO/Release.key" | gpg --dearmor -o /usr/share/keyrings/obs-onedrive.gpg; then \
        echo "deb [signed-by=/usr/share/keyrings/obs-onedrive.gpg] $OBS_REPO/ ./" > /etc/apt/sources.list.d/onedrive.list; \
    else \
        echo "WARNING: openSUSE Build Service not reachable, using Ubuntu's older onedrive package"; \
        rm -f /usr/share/keyrings/obs-onedrive.gpg; \
    fi; \
    apt-get update && apt-get install -y --no-install-recommends onedrive && rm -rf /var/lib/apt/lists/*; \
    onedrive --version || true

# Unprivileged user; the ubuntu image already has "ubuntu" with uid 1000.
RUN usermod -l tester -d /home/tester -m ubuntu && groupmod -n tester ubuntu \
    && mkdir -p /build /home/tester/OneDrive /home/tester/.config/onedrive \
    && chown -R tester:tester /build /home/tester

COPY --chmod=755 entrypoint.sh smoke-test.sh /usr/local/bin/
COPY --chmod=755 fake-onedrive /usr/local/bin/fake-onedrive

USER tester
ENV HOME=/home/tester \
    LANG=en_US.UTF-8 \
    DISPLAY=:1 \
    QT_VERSION=6 \
    ONEDRIVE_MODE=fake \
    ONEDRIVE_ARGS="" \
    APP_LANG=""
WORKDIR /home/tester
EXPOSE 6080

ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
CMD ["desktop"]

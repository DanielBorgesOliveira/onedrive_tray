# Test environment

A Docker container with a small Linux desktop (Openbox and a system tray) that
you open in your web browser. It builds onedrive_tray from your working copy
with Qt 6 or Qt 5, runs the unit tests and starts the app. It works on Linux,
macOS and Windows (Docker Desktop).

The repository is mounted read-only, so edit the code on your machine and
restart the container to rebuild. Build output is kept in a Docker volume, so
rebuilds are incremental.

## Quick start

From the repository root:

```
docker compose -f test-env/compose.yaml up --build qt6
```

Then open <http://localhost:6080/vnc.html?autoconnect=1&resize=scale>. The
OneDrive icon is in the top-right corner:

- left click: Recent events window
- right click: menu
- middle click: PID of the onedrive process

To test the Qt 5 build instead, run the `qt5` service. It is served on port
6081: <http://localhost:6081/vnc.html?autoconnect=1&resize=scale>

```
docker compose -f test-env/compose.yaml up --build qt5
```

Stop with `Ctrl+C`, or `docker compose -f test-env/compose.yaml down`.

## Options

Set these as environment variables before `docker compose up` (in PowerShell:
`$env:APP_LANG="fr_FR.UTF-8"`):

| Variable | Default | Description |
| --- | --- | --- |
| `ONEDRIVE_MODE` | `fake` | `fake` uses a simulated onedrive client, `real` uses the abraunegg client installed in the image |
| `ONEDRIVE_ARGS` | app default (`--verbose --monitor`) | Value passed to `--onedrive-args` |
| `APP_LANG` | English | Locale of the app, e.g. `fr_FR.UTF-8`, `de_DE.UTF-8`, `es_ES.UTF-8`, `it_IT.UTF-8`, `nl_NL.UTF-8`, `cs_CZ.UTF-8`, `pt_BR.UTF-8` |

## Fake OneDrive (default)

`fake-onedrive` prints the same kind of output as `onedrive --monitor` every 20
seconds: downloads, uploads, new folders, renames, deletions, the remaining
free space, and an error on stderr every third cycle. You can test everything
except a real sync, with no Microsoft account.

## Real OneDrive

The image contains the abraunegg onedrive client: the current build from the
openSUSE Build Service if it was reachable when the image was built, otherwise
Ubuntu's older package (the build log says which). Its configuration and the
synced files are kept in the `onedrive-config` and `onedrive-data` volumes,
which are separate from your machine's files.

1. Log in once. This asks you to open a Microsoft URL and paste back the
   address you are redirected to:

   ```
   docker compose -f test-env/compose.yaml run --rm qt6 shell
   onedrive    # follow the login instructions, then type exit
   ```

   Consider a test account, or a `sync_list` in `~/.config/onedrive/` that
   limits the sync to one folder.

2. Start the desktop with the real client:

   ```
   ONEDRIVE_MODE=real docker compose -f test-env/compose.yaml up qt6
   ```

To log out and delete the test data: `docker compose -f test-env/compose.yaml down -v`.

## Other commands

```
# Build and run the unit tests only
docker compose -f test-env/compose.yaml run --rm qt6 build

# Headless smoke test (also run by CI): starts the app with the fake client,
# opens the events window and checks the results
docker compose -f test-env/compose.yaml run --rm qt5 smoke-test

# Shell inside the container
docker compose -f test-env/compose.yaml run --rm qt6 shell
```

If the app exits (for example with *Quit OneDrive*), it is restarted after 3
seconds. Right-click the desktop to open a terminal.

# Mumble VoIP updates

The updater checks only this repository's GitHub Releases:

`https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json`

Every release intended for the updater must include an `update.json` asset. The
Windows x64 format is:

```json
{
  "version": "1.5.945",
  "windows-x64": {
    "sha256": "<64 hexadecimal characters>"
  }
}
```

The client accepts only the numeric version and the SHA-256 digest. It does not
accept a download URL from the manifest. It constructs the installer URL using
the fixed repository, version, and asset name:

`https://github.com/DmitriyKok/mumble-voip-client/releases/download/v<version>/mumble_client-<version>-x64.exe`

Manifest and installer redirects are followed manually and only over HTTPS to
the expected repository release path or GitHub's release asset host. The
installer download is limited to 256 MiB. The client streams it to a temporary
file while calculating SHA-256, then atomically saves it only when the digest
matches the manifest. Invalid, incomplete, oversized, or cancelled downloads
are discarded.

The installer is saved under the user's local application data directory, in
`Mumble/updates`. If that location cannot be written, the updater uses
`%TEMP%/Mumble/updates`. It never writes the installer into `Program Files`.

On Windows x64, after a successful download the user can run the installer or
open its folder. Running it requires a separate confirmation; Mumble never
installs an update silently. Other platforms retain the release-page link.
Windows may show UAC or SmartScreen warnings because the installer is not
code-signed.

The update check does not send the installed version, operating system, locale,
or binary hash. Startup checks only notify the user; downloading starts only
after the user selects **Download update**. Builds can disable the updater with
`-Dfork-update-check=OFF`.

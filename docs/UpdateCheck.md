# Mumble VoIP update checks

The Mumble VoIP client checks only this repository's GitHub Releases:

`https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json`

Every release intended for the updater must include an `update.json` asset. The current notification-only format is:

```json
{
  "version": "1.5.942"
}
```

The client does not accept a URL from this file. It constructs the release page using the validated version and the fixed repository URL, so a malformed or modified manifest cannot make the updater open a third-party site. Redirects are accepted only over HTTPS from the repository's GitHub release paths or GitHub's release-asset host.

The check is a plain request for the manifest. It does not send the installed version, operating system, locale, or binary hash. A newer release produces a notification; the client opens the release page only if the user chooses **Open release page**. It does not download or run an installer.

Version 1.5.941 does not contain this updater, so the first install of 1.5.942 must be done manually. The 1.5.942 release should include the `update.json` asset so later versions can be discovered.

Builds can disable this feature with `-Dfork-update-check=OFF`. The old `version-check` CMake option and Mumble's official update service are not used.

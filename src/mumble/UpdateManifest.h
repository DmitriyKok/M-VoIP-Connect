// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_UPDATEMANIFEST_H_
#define MUMBLE_MUMBLE_UPDATEMANIFEST_H_

#include "Version.h"

#include <QtCore/QByteArray>
#include <QtCore/QUrl>

namespace UpdateManifest {

/// The only manifest URL used by the Mumble VoIP update checker.
QUrl latestManifestUrl();

/// Whether an HTTPS redirect remains within the repository's release hosting.
bool isAllowedManifestRedirect(const QUrl &url);

/// Whether an installer request/redirect is for the fixed Windows x64 asset or GitHub's asset CDN.
bool isAllowedInstallerRedirect(const QUrl &url, Version::full_t version);

/// Construct the release page URL from a validated version.
QUrl releasePageUrl(Version::full_t version);

/// Construct the installer URL from a validated version. The manifest cannot supply a URL.
QUrl installerDownloadUrl(Version::full_t version);

/// Parse a manifest containing a numeric version and the expected Windows x64 installer SHA-256.
bool parse(const QByteArray &data, Version::full_t &version, QByteArray &sha256);

} // namespace UpdateManifest

#endif

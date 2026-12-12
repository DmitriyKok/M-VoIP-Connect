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

/// Whether an HTTPS redirect remains within GitHub's release hosting.
bool isAllowedRedirect(const QUrl &url);

/// Parse a manifest and construct its release page from the validated version.
/// The manifest is deliberately not allowed to supply a link to open.
bool parse(const QByteArray &data, Version::full_t &version, QUrl &releaseUrl);

} // namespace UpdateManifest

#endif

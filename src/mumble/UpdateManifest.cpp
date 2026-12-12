// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "UpdateManifest.h"

#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonParseError>
#include <QtCore/QRegularExpression>

#include <limits>

namespace UpdateManifest {

namespace {
const QString REPOSITORY_PATH = QStringLiteral("/DmitriyKok/mumble-voip-client/releases/");
const QString RELEASES_HOST  = QStringLiteral("github.com");
const QString ASSETS_HOST    = QStringLiteral("release-assets.githubusercontent.com");
} // namespace

QUrl latestManifestUrl() {
	return QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json"));
}

bool isAllowedRedirect(const QUrl &url) {
	if (!url.isValid() || url.scheme() != QLatin1String("https") || !url.userInfo().isEmpty()
		|| (url.port(-1) != -1 && url.port(-1) != 443)) {
		return false;
	}

	const QString host = url.host().toLower();
	if (host == RELEASES_HOST) {
		return url.path().startsWith(REPOSITORY_PATH, Qt::CaseInsensitive);
	}

	return host == ASSETS_HOST;
}

bool parse(const QByteArray &data, Version::full_t &version, QUrl &releaseUrl) {
	QJsonParseError error;
	const QJsonDocument document = QJsonDocument::fromJson(data, &error);
	if (error.error != QJsonParseError::NoError || !document.isObject()) {
		return false;
	}

	const QJsonValue versionValue = document.object().value(QStringLiteral("version"));
	if (!versionValue.isString()) {
		return false;
	}

	const QString versionString = versionValue.toString();
	static const QRegularExpression versionPattern(QStringLiteral("^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)$"));
	const QRegularExpressionMatch match = versionPattern.match(versionString);
	if (!match.hasMatch()) {
		return false;
	}

	bool majorOK = false;
	bool minorOK = false;
	bool patchOK = false;
	const uint major = match.captured(1).toUInt(&majorOK);
	const uint minor = match.captured(2).toUInt(&minorOK);
	const uint patch = match.captured(3).toUInt(&patchOK);
	const uint maxComponent = std::numeric_limits< Version::component_t >::max();
	if (!majorOK || !minorOK || !patchOK || major > maxComponent || minor > maxComponent || patch > maxComponent) {
		return false;
	}

	const Version::full_t parsedVersion =
		Version::fromComponents(static_cast< Version::component_t >(major), static_cast< Version::component_t >(minor),
								static_cast< Version::component_t >(patch));

	// Construct the target ourselves rather than trusting any URL from the manifest.
	const QUrl parsedReleaseUrl(
		QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/tag/v%1").arg(versionString));
	version    = parsedVersion;
	releaseUrl = parsedReleaseUrl;
	return true;
}

} // namespace UpdateManifest

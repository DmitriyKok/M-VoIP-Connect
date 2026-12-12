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
const QString INSTALLER_ASSET_PREFIX = QStringLiteral("/github-production-release-asset/");

bool isSecureGitHubUrl(const QUrl &url) {
	return url.isValid() && url.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0
		   && url.userInfo().isEmpty() && (url.port(-1) == -1 || url.port(-1) == 443) && url.fragment().isEmpty();
}

QString installerPath(Version::full_t version) {
	const QString versionString = Version::toString(version);
	return QStringLiteral("/DmitriyKok/mumble-voip-client/releases/download/v%1/mumble_client-%1-x64.exe")
		.arg(versionString);
}
} // namespace

QUrl latestManifestUrl() {
	return QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json"));
}

bool isAllowedManifestRedirect(const QUrl &url) {
	if (!isSecureGitHubUrl(url)) {
		return false;
	}

	const QString host = url.host().toLower();
	if (host == RELEASES_HOST) {
		return url.path().startsWith(REPOSITORY_PATH, Qt::CaseInsensitive);
	}

	return host == ASSETS_HOST;
}

bool isAllowedInstallerRedirect(const QUrl &url, Version::full_t version) {
	if (!isSecureGitHubUrl(url)) {
		return false;
	}

	const QString host = url.host().toLower();
	if (host == RELEASES_HOST) {
		return url.path().compare(installerPath(version), Qt::CaseSensitive) == 0;
	}

	return host == ASSETS_HOST && url.path().startsWith(INSTALLER_ASSET_PREFIX, Qt::CaseSensitive);
}

QUrl releasePageUrl(Version::full_t version) {
	return QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/tag/v%1")
				.arg(Version::toString(version)));
}

QUrl installerDownloadUrl(Version::full_t version) {
	QUrl url;
	url.setScheme(QStringLiteral("https"));
	url.setHost(RELEASES_HOST);
	url.setPath(installerPath(version));
	return url;
}

bool parse(const QByteArray &data, Version::full_t &version, QByteArray &sha256) {
	QJsonParseError error;
	const QJsonDocument document = QJsonDocument::fromJson(data, &error);
	if (error.error != QJsonParseError::NoError || !document.isObject()) {
		return false;
	}

	const QJsonValue versionValue = document.object().value(QStringLiteral("version"));
	if (!versionValue.isString()) {
		return false;
	}
	const QJsonValue windowsValue = document.object().value(QStringLiteral("windows-x64"));
	if (!windowsValue.isObject()) {
		return false;
	}
	const QJsonValue sha256Value = windowsValue.toObject().value(QStringLiteral("sha256"));
	if (!sha256Value.isString()) {
		return false;
	}
	const QByteArray parsedSha256 = sha256Value.toString().toLatin1();
	static const QRegularExpression sha256Pattern(QStringLiteral("^[A-Fa-f0-9]{64}$"));
	if (!sha256Pattern.match(QString::fromLatin1(parsedSha256)).hasMatch()) {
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

	// The version and digest are the only inputs accepted. Installer URLs are constructed separately.
	version = parsedVersion;
	sha256  = parsedSha256.toLower();
	return true;
}

} // namespace UpdateManifest

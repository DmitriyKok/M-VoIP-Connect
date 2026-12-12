// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "UpdateManifest.h"

#include <QtTest/QtTest>

class TestUpdateManifest : public QObject {
	Q_OBJECT

private slots:
	void parsesVersionAndBuildsTrustedReleaseUrl();
	void rejectsMalformedOrUnsupportedVersions();
	void restrictsRedirectHostsAndPaths();
};

void TestUpdateManifest::parsesVersionAndBuildsTrustedReleaseUrl() {
	Version::full_t version = Version::UNKNOWN;
	QUrl releaseUrl;
	const QByteArray manifest = QByteArrayLiteral("{\"version\":\"1.5.942\",\"url\":\"https://example.invalid/installer.exe\"}");
	QVERIFY(UpdateManifest::parse(manifest, version, releaseUrl));
	QCOMPARE(version, Version::fromComponents(1, 5, 942));
	QCOMPARE(releaseUrl,
			 QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/tag/v1.5.942")));
	QCOMPARE(UpdateManifest::latestManifestUrl(),
			 QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json")));
}

void TestUpdateManifest::rejectsMalformedOrUnsupportedVersions() {
	const QList< QByteArray > invalidManifests = {
		QByteArrayLiteral("{"),
		QByteArrayLiteral(R"({"version":1})"),
		QByteArrayLiteral(R"({"version":"v1.5.942"})"),
		QByteArrayLiteral(R"({"version":"1.5.942-mumble-voip"})"),
		QByteArrayLiteral(R"({"version":"01.5.942"})"),
		QByteArrayLiteral(R"({"version":"65536.1.1"})")
	};

	for (const QByteArray &manifest : invalidManifests) {
		Version::full_t version = Version::fromComponents(2, 3, 4);
		QUrl releaseUrl(QStringLiteral("https://example.invalid/keep"));
		QVERIFY(!UpdateManifest::parse(manifest, version, releaseUrl));
		QCOMPARE(version, Version::fromComponents(2, 3, 4));
		QCOMPARE(releaseUrl, QUrl(QStringLiteral("https://example.invalid/keep")));
	}
}

void TestUpdateManifest::restrictsRedirectHostsAndPaths() {
	QVERIFY(UpdateManifest::isAllowedRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.942/update.json"))));
	QVERIFY(UpdateManifest::isAllowedRedirect(
		QUrl(QStringLiteral("https://release-assets.githubusercontent.com/github-production-release-asset/asset"))));

	QVERIFY(!UpdateManifest::isAllowedRedirect(QUrl(QStringLiteral("http://github.com/DmitriyKok/mumble-voip-client/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/another-repository/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedRedirect(
		QUrl(QStringLiteral("https://github.com.evil.example/DmitriyKok/mumble-voip-client/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedRedirect(QUrl(QStringLiteral("https://updates.example.com/manifest.json"))));
}

QTEST_MAIN(TestUpdateManifest)
#include "TestUpdateManifest.moc"

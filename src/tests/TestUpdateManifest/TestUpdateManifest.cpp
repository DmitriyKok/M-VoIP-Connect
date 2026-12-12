// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "UpdateManifest.h"

#include <QtTest/QtTest>

class TestUpdateManifest : public QObject {
	Q_OBJECT

private slots:
	void parsesVersionAndBuildsTrustedInstallerUrl();
	void rejectsMalformedOrUnsupportedVersions();
	void restrictsManifestRedirectHostsAndPaths();
	void restrictsInstallerRedirectHostsAndPaths();
};

void TestUpdateManifest::parsesVersionAndBuildsTrustedInstallerUrl() {
	Version::full_t version = Version::UNKNOWN;
	QByteArray sha256;
	const QByteArray manifest = QByteArrayLiteral(
		"{\"version\":\"1.5.944\",\"windows-x64\":{\"sha256\":\"A1B2C3D4E5F60718293A4B5C6D7E8F90123456789ABCDEF0123456789ABCDEF0\"},"
		"\"url\":\"https://example.invalid/installer.exe\"}");
	QVERIFY(UpdateManifest::parse(manifest, version, sha256));
	QCOMPARE(version, Version::fromComponents(1, 5, 944));
	QCOMPARE(sha256, QByteArrayLiteral("a1b2c3d4e5f60718293a4b5c6d7e8f90123456789abcdef0123456789abcdef0"));
	QCOMPARE(UpdateManifest::installerDownloadUrl(version),
			 QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe")));
	QCOMPARE(UpdateManifest::releasePageUrl(version),
			 QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/tag/v1.5.944")));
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
		QByteArrayLiteral(R"({"version":"65536.1.1","windows-x64":{"sha256":"0000000000000000000000000000000000000000000000000000000000000000"}})"),
		QByteArrayLiteral(R"({"version":"1.5.944"})"),
		QByteArrayLiteral(R"({"version":"1.5.944","windows-x64":{"sha256":123}})"),
		QByteArrayLiteral(R"({"version":"1.5.944","windows-x64":{"sha256":"not-a-hash"}})"),
		QByteArrayLiteral(R"({"version":"1.5.944","windows-x64":{"sha256":"00000000000000000000000000000000000000000000000000000000000000000"}})")
	};

	for (const QByteArray &manifest : invalidManifests) {
		Version::full_t version = Version::fromComponents(2, 3, 4);
		QByteArray sha256 = QByteArrayLiteral("keep");
		QVERIFY(!UpdateManifest::parse(manifest, version, sha256));
		QCOMPARE(version, Version::fromComponents(2, 3, 4));
		QCOMPARE(sha256, QByteArrayLiteral("keep"));
	}
}

void TestUpdateManifest::restrictsManifestRedirectHostsAndPaths() {
	QVERIFY(UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json"))));
	QVERIFY(UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.942/update.json"))));
	QVERIFY(UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://release-assets.githubusercontent.com/github-production-release-asset/asset"))));

	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(QUrl(QStringLiteral("http://github.com/DmitriyKok/mumble-voip-client/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/another-repository/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com.evil.example/DmitriyKok/mumble-voip-client/releases/"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(QUrl(QStringLiteral("https://updates.example.com/manifest.json"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://user@github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com:8443/DmitriyKok/mumble-voip-client/releases/latest/download/update.json"))));
	QVERIFY(!UpdateManifest::isAllowedManifestRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/latest/download/update.json#fragment"))));
}

void TestUpdateManifest::restrictsInstallerRedirectHostsAndPaths() {
	const Version::full_t version = Version::fromComponents(1, 5, 944);
	QVERIFY(UpdateManifest::isAllowedInstallerRedirect(UpdateManifest::installerDownloadUrl(version), version));
	QVERIFY(UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://release-assets.githubusercontent.com/github-production-release-asset/asset?signature=x")),
		version));

	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("http://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe")),
		version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/another-repository/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe")),
		version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.943/mumble_client-1.5.943-x64.exe")),
		version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://github.com.evil.example/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe")),
		version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://example.invalid/mumble_client-1.5.944-x64.exe")), version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://release-assets.githubusercontent.com/untrusted/path")), version));
	QVERIFY(!UpdateManifest::isAllowedInstallerRedirect(
		QUrl(QStringLiteral("https://user@github.com/DmitriyKok/mumble-voip-client/releases/download/v1.5.944/mumble_client-1.5.944-x64.exe")),
		version));
}

QTEST_MAIN(TestUpdateManifest)
#include "TestUpdateManifest.moc"

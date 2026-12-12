// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "TunnelList.h"

#include <QtCore/QFile>
#include <QtTest/QtTest>

class TestTunnelList : public QObject {
	Q_OBJECT

private slots:
	void parsesTunnelList();
	void parsesPublishedTunnelList();
	void acceptsEmptyTunnelList();
	void rejectsMalformedListWithoutChangingOutput();
	void rejectsUntrustedTunnelHostname();
	void ordersCandidatesAndHonorsDisabledHosts();
	void limitsCandidatesToSupportedServers();
	void supportsOnlySubdomainsOfMumbleVoip();
	void ordersDefaultAndPreferredTunnels();
	void acceptsIPv4Literals();
	void parsesOptionalAddressMaps();
	void ignoresInvalidOptionalAddressMaps();
	void buildsConnectionOrder();
	void expandsServerAndTunnelAddressFallbacks();
};

void TestTunnelList::parsesTunnelList() {
	QStringList hostnames;
	QVERIFY(TunnelList::parse(
		QByteArrayLiteral(R"({"version":1,"tunnels":["tunnel-fr.mumble-voip.com","TUNNEL-fi.mumble-voip.com"]})"),
		hostnames));
	QCOMPARE(hostnames,
			 QStringList({ QStringLiteral("tunnel-fr.mumble-voip.com"), QStringLiteral("tunnel-fi.mumble-voip.com") }));
}

void TestTunnelList::parsesPublishedTunnelList() {
	QFile file(QStringLiteral(TUNNEL_LIST_PATH));
	QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(file.errorString()));

	TunnelList::Configuration configuration;
	QString error;
	QVERIFY2(TunnelList::parse(file.readAll(), configuration, &error), qPrintable(error));
	QCOMPARE(configuration.hostnames,
			 (QStringList{ QStringLiteral("tunnel-fi.mumble-voip.com"), QStringLiteral("tunnel-fr.mumble-voip.com"),
						  QStringLiteral("tunnel-pl.mumble-voip.com") }));
	QCOMPARE(configuration.directAddresses.value(QStringLiteral("s1.mumble-voip.com")),
			 (QStringList{ QStringLiteral("139.100.227.221") }));
	QCOMPARE(configuration.directAddresses.value(QStringLiteral("s2.mumble-voip.com")),
			 (QStringList{ QStringLiteral("139.100.227.16") }));
	QCOMPARE(configuration.tunnelAddresses.size(), 3);
	QCOMPARE(configuration.tunnelAddresses.value(QStringLiteral("tunnel-fi.mumble-voip.com")),
			 (QStringList{ QStringLiteral("193.84.2.244") }));
	QCOMPARE(configuration.tunnelAddresses.value(QStringLiteral("tunnel-fr.mumble-voip.com")),
			 (QStringList{ QStringLiteral("151.80.146.209") }));
	QCOMPARE(configuration.tunnelAddresses.value(QStringLiteral("tunnel-pl.mumble-voip.com")),
			 (QStringList{ QStringLiteral("151.243.196.13") }));
}

void TestTunnelList::acceptsEmptyTunnelList() {
	QStringList hostnames = TunnelList::builtInHostnames();
	QVERIFY(TunnelList::parse(QByteArrayLiteral(R"({"version":1,"tunnels":[]})"), hostnames));
	QVERIFY(hostnames.isEmpty());
	QVERIFY(TunnelList::candidates(QStringLiteral("s1.mumble-voip.com"), true, hostnames, QString(), {}).isEmpty());
}

void TestTunnelList::rejectsMalformedListWithoutChangingOutput() {
	QStringList hostnames = { QStringLiteral("keep-this-value") };
	QVERIFY(!TunnelList::parse(QByteArrayLiteral("{"), hostnames));
	QCOMPARE(hostnames, QStringList({ QStringLiteral("keep-this-value") }));
}

void TestTunnelList::rejectsUntrustedTunnelHostname() {
	QStringList hostnames;
	QVERIFY(!TunnelList::parse(
		QByteArrayLiteral(R"({"version":1,"tunnels":["tunnel-ok.mumble-voip.com","attacker.example"]})"), hostnames));
	QVERIFY(hostnames.isEmpty());
	const QString hostnameSuffix = QStringLiteral(".mumble-voip.com");
	QVERIFY(
		TunnelList::isValidTunnelHostname(QStringLiteral("tunnel-") + QString(56, QLatin1Char('a')) + hostnameSuffix));
	QVERIFY(
		!TunnelList::isValidTunnelHostname(QStringLiteral("tunnel-") + QString(57, QLatin1Char('a')) + hostnameSuffix));
	QVERIFY(!TunnelList::isValidTunnelHostname(QStringLiteral("tunnel-ok.mumble-voip.com\n")));
}

void TestTunnelList::ordersCandidatesAndHonorsDisabledHosts() {
	const QStringList available  = { QStringLiteral("tunnel-fr.mumble-voip.com"),
                                    QStringLiteral("tunnel-fi.mumble-voip.com"),
                                    QStringLiteral("tunnel-pl.mumble-voip.com") };
	const QStringList disabled   = { QStringLiteral("tunnel-fi.mumble-voip.com") };
	const QStringList candidates = TunnelList::candidates(QStringLiteral("s1.mumble-voip.com"), true, available,
														  QStringLiteral("tunnel-pl.mumble-voip.com"), disabled);
	QCOMPARE(candidates,
			 QStringList({ QStringLiteral("tunnel-pl.mumble-voip.com"), QStringLiteral("tunnel-fr.mumble-voip.com") }));
	// The selected default is enabled even if a stale disabled setting still contains it.
	QCOMPARE(TunnelList::candidates(QStringLiteral("s1.mumble-voip.com"), true, available,
									QStringLiteral("tunnel-fi.mumble-voip.com"), disabled),
			 QStringList({ QStringLiteral("tunnel-fi.mumble-voip.com"), QStringLiteral("tunnel-fr.mumble-voip.com"),
						   QStringLiteral("tunnel-pl.mumble-voip.com") }));
}

void TestTunnelList::limitsCandidatesToSupportedServers() {
	const QStringList available = TunnelList::builtInHostnames();
	QVERIFY(TunnelList::candidates(QStringLiteral("s1.mumble-voip.com"), true, available, available.first(), {}).size()
			== available.size());
	QVERIFY(TunnelList::candidates(QStringLiteral("other.example"), true, available, available.first(), {}).isEmpty());
	QVERIFY(TunnelList::candidates(QStringLiteral("s2.mumble-voip.com"), false, available, available.first(), {})
				.isEmpty());
}

void TestTunnelList::supportsOnlySubdomainsOfMumbleVoip() {
	QVERIFY(TunnelList::isSupportedServerHostname(QStringLiteral("s1.mumble-voip.com")));
	QVERIFY(TunnelList::isSupportedServerHostname(QStringLiteral("Voice.Europe.MUMBLE-VOIP.COM.")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("mumble-voip.com")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("mumble-voip.com.")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("s1.mumble-voip.com.evil")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("notmumble-voip.com")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("example.com")));
	QVERIFY(!TunnelList::isSupportedServerHostname(QStringLiteral("s1..mumble-voip.com")));
}

void TestTunnelList::ordersDefaultAndPreferredTunnels() {
	const QStringList candidates = { QStringLiteral("tunnel-fi.mumble-voip.com"),
									 QStringLiteral("tunnel-fr.mumble-voip.com"),
									 QStringLiteral("tunnel-pl.mumble-voip.com") };
	// Default tunnel wins over the previously successful one.
	QCOMPARE(TunnelList::orderCandidates(candidates, QStringLiteral("tunnel-pl.mumble-voip.com"),
										 QStringLiteral("tunnel-fi.mumble-voip.com")),
			 QStringList({ candidates.at(2), candidates.at(0), candidates.at(1) }));
	// Without a default, the previously successful tunnel is tried first.
	QCOMPARE(TunnelList::orderCandidates(candidates, QString(), QStringLiteral("TUNNEL-pl.mumble-voip.com")),
			 QStringList({ candidates.at(2), candidates.at(0), candidates.at(1) }));
	// No preferred tunnel leaves the original order.
	QCOMPARE(TunnelList::orderCandidates(candidates, QString(), QString()), candidates);
	// A preferred tunnel that is no longer in the list is ignored.
	QCOMPARE(TunnelList::orderCandidates(candidates, QString(), QStringLiteral("tunnel-disabled.mumble-voip.com")),
			 candidates);
}

void TestTunnelList::acceptsIPv4Literals() {
	QStringList hostnames;
	QVERIFY(TunnelList::parse(
		QByteArrayLiteral(
			R"({"version":1,"tunnels":["tunnel-fi.mumble-voip.com","tunnel-fr.mumble-voip.com","tunnel-pl.mumble-voip.com","193.84.2.244","151.80.146.209","151.243.196.13"]})"),
		hostnames));
	QCOMPARE(hostnames, TunnelList::builtInHostnames());
	QVERIFY(TunnelList::isValidTunnelEntry(QStringLiteral("151.80.146.209")));
	QVERIFY(!TunnelList::isValidTunnelEntry(QStringLiteral("999.1.1.1")));
	QVERIFY(!TunnelList::isValidTunnelEntry(QStringLiteral("01.2.3.4")));
	QVERIFY(!TunnelList::isValidTunnelEntry(QStringLiteral("example.com")));
}

void TestTunnelList::parsesOptionalAddressMaps() {
	TunnelList::Configuration configuration;
	QVERIFY(TunnelList::parse(
		QByteArrayLiteral(
			R"({"version":1,"tunnels":["tunnel-fi.mumble-voip.com","tunnel-fr.mumble-voip.com"],"direct":{"S1.MUMBLE-VOIP.COM.":["192.0.2.10","192.0.2.11"],"mumble-voip.com":["192.0.2.12"],"evil.example":["192.0.2.13"]},"tunnelIps":{"tunnel-fi.mumble-voip.com":["198.51.100.20"],"tunnel-unknown.mumble-voip.com":["198.51.100.21"]}})"),
		configuration));
	QCOMPARE(configuration.directAddresses.value(QStringLiteral("s1.mumble-voip.com")),
			 QStringList({ QStringLiteral("192.0.2.10"), QStringLiteral("192.0.2.11") }));
	QCOMPARE(configuration.directAddresses.size(), 1);
	QCOMPARE(configuration.tunnelAddresses.value(QStringLiteral("tunnel-fi.mumble-voip.com")),
			 QStringList({ QStringLiteral("198.51.100.20") }));
	QCOMPARE(configuration.tunnelAddresses.size(), 1);
}

void TestTunnelList::ignoresInvalidOptionalAddressMaps() {
	TunnelList::Configuration configuration;
	QVERIFY(TunnelList::parse(
		QByteArrayLiteral(
			R"({"version":1,"tunnels":["tunnel-fi.mumble-voip.com"],"direct":{"s1.mumble-voip.com":["999.0.0.1"],"s2.mumble-voip.com":["192.0.2.2","192.0.2.2"],"s3.mumble-voip.com":["192.0.2.3","192.0.2.4","192.0.2.5","192.0.2.6","192.0.2.7"]},"tunnelIps":{"tunnel-fi.mumble-voip.com":["bad-ip"]}})"),
		configuration));
	QCOMPARE(configuration.hostnames, QStringList({ QStringLiteral("tunnel-fi.mumble-voip.com") }));
	QVERIFY(configuration.directAddresses.isEmpty());
	QVERIFY(configuration.tunnelAddresses.isEmpty());

	QVERIFY(TunnelList::parse(
		QByteArrayLiteral(R"({"version":1,"tunnels":["tunnel-fi.mumble-voip.com"],"direct":false,"tunnelIps":[]})"),
		configuration));
	QVERIFY(configuration.directAddresses.isEmpty());
	QVERIFY(configuration.tunnelAddresses.isEmpty());
}

void TestTunnelList::buildsConnectionOrder() {
	const QString server      = QStringLiteral("s1.mumble-voip.com");
	const QStringList tunnels = { QStringLiteral("tunnel-fi.mumble-voip.com"),
								  QStringLiteral("tunnel-fr.mumble-voip.com") };
	QCOMPARE(TunnelList::connectionOrder(server, false, tunnels),
			 QStringList({ server, tunnels.at(0), tunnels.at(1) }));
	QCOMPARE(TunnelList::connectionOrder(server, true, tunnels), tunnels);
	QVERIFY(TunnelList::connectionOrder(server, true, {}).isEmpty());
	QCOMPARE(TunnelList::connectionOrder(QStringLiteral("other.example"), true, {}),
			 QStringList({ QStringLiteral("other.example") }));
}

void TestTunnelList::expandsServerAndTunnelAddressFallbacks() {
	const QString server = QStringLiteral("s1.mumble-voip.com");
	const QStringList serverAddresses = { QStringLiteral("192.0.2.1"), QStringLiteral("192.0.2.2") };
	const QStringList tunnels = { QStringLiteral("tunnel-fi.mumble-voip.com"),
								  QStringLiteral("tunnel-fr.mumble-voip.com") };
	const TunnelList::AddressMap tunnelAddresses = {
		{ QStringLiteral("tunnel-fi.mumble-voip.com"), QStringList({ QStringLiteral("198.51.100.20") }) },
		{ QStringLiteral("tunnel-fr.mumble-voip.com"), QStringList({ QStringLiteral("198.51.100.21") }) }
	};
	QCOMPARE(TunnelList::connectionOrder(server, false, serverAddresses, tunnels, tunnelAddresses,
										  QStringLiteral("192.0.2.2")),
			 QStringList({ server, QStringLiteral("192.0.2.2"), QStringLiteral("192.0.2.1"), tunnels.at(0),
							QStringLiteral("198.51.100.20"), tunnels.at(1), QStringLiteral("198.51.100.21") }));
	QCOMPARE(TunnelList::connectionOrder(server, true, serverAddresses, tunnels, tunnelAddresses),
			 QStringList({ tunnels.at(0), QStringLiteral("198.51.100.20"), tunnels.at(1),
							QStringLiteral("198.51.100.21") }));
	QVERIFY(TunnelList::isServerAddress(QStringLiteral("192.0.2.1"), server, serverAddresses));
	QVERIFY(!TunnelList::isServerAddress(QStringLiteral("192.0.2.1"), QStringLiteral("example.com"), serverAddresses));
	QVERIFY(TunnelList::isTunnelTarget(QStringLiteral("198.51.100.20"), tunnels, tunnelAddresses));
	QCOMPARE(TunnelList::tunnelHostnameForTarget(QStringLiteral("198.51.100.20"), tunnels, tunnelAddresses),
			 tunnels.at(0));
}

QTEST_APPLESS_MAIN(TestTunnelList)
#include "TestTunnelList.moc"

// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_TUNNELLIST_H_
#define MUMBLE_MUMBLE_TUNNELLIST_H_

#include <QtCore/QByteArray>
#include <QtCore/QHash>
#include <QtCore/QStringList>

class TunnelList {
public:
	using AddressMap = QHash< QString, QStringList >;

	struct Configuration {
		QStringList hostnames;
		AddressMap directAddresses;
		AddressMap tunnelAddresses;
	};

	static constexpr int MaximumDocumentSize = 128 * 1024;
	static constexpr int MaximumTunnels      = 50;
	static constexpr int MaximumAddressMapEntries = 100;
	static constexpr int MaximumAddressesPerHostname = 4;

	static QStringList builtInHostnames();
	static bool parse(const QByteArray &document, QStringList &hostnames, QString *error = nullptr);
	static bool parse(const QByteArray &document, Configuration &configuration, QString *error = nullptr);
	static QStringList candidates(const QString &serverHostname, bool enabled, const QStringList &availableHostnames,
								  const QString &defaultHostname, const QStringList &disabledHostnames);
	static QStringList orderCandidates(const QStringList &candidates, const QString &defaultHostname,
									   const QString &preferredHostname);
	static QStringList connectionOrder(const QString &serverHostname, bool forceTunnel,
									   const QStringList &tunnelCandidates);
	static QStringList connectionOrder(const QString &serverHostname, bool forceTunnel,
									   const QStringList &serverAddresses, const QStringList &tunnelCandidates,
									   const AddressMap &tunnelAddresses, const QString &preferredAddress = QString());
	static QString tunnelHostnameForTarget(const QString &target, const QStringList &tunnelCandidates,
											const AddressMap &tunnelAddresses);
	static bool isTunnelTarget(const QString &target, const QStringList &tunnelCandidates,
							   const AddressMap &tunnelAddresses);
	static bool isServerAddress(const QString &target, const QString &serverHostname,
								const QStringList &serverAddresses);
	static QString normalizedHostname(const QString &hostname);
	static bool isSupportedServerHostname(const QString &hostname);
	static bool isValidTunnelHostname(const QString &hostname);
	static bool isIPv4Literal(const QString &entry);
	static bool isValidTunnelEntry(const QString &entry);
};

#endif // MUMBLE_MUMBLE_TUNNELLIST_H_

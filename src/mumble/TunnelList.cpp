// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "TunnelList.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonParseError>
#include <QtCore/QRegularExpression>
#include <QtCore/QSet>

namespace {
TunnelList::AddressMap parseAddressMap(const QJsonValue &value, const QSet< QString > &allowedHostnames,
										   bool serverAddressMap) {
	TunnelList::AddressMap addresses;
	if (!value.isObject()) {
		return addresses;
	}

	const QJsonObject object = value.toObject();
	if (object.size() > TunnelList::MaximumAddressMapEntries) {
		return addresses;
	}

	for (const QString &key : object.keys()) {
		const QString hostname = TunnelList::normalizedHostname(key);
		const bool validKey = serverAddressMap
						  ? TunnelList::isSupportedServerHostname(hostname)
						  : (TunnelList::isValidTunnelHostname(hostname) && allowedHostnames.contains(hostname));
		if (!validKey || addresses.contains(hostname)) {
			continue;
		}

		const QJsonValue valueForHostname = object.value(key);
		if (!valueForHostname.isArray()) {
			continue;
		}

		const QJsonArray array = valueForHostname.toArray();
		if (array.isEmpty() || array.size() > TunnelList::MaximumAddressesPerHostname) {
			continue;
		}

		QStringList parsedAddresses;
		QSet< QString > uniqueAddresses;
		bool validAddresses = true;
		for (const QJsonValue &addressValue : array) {
			if (!addressValue.isString()) {
				validAddresses = false;
				break;
			}

			const QString address = addressValue.toString();
			if (!TunnelList::isIPv4Literal(address) || uniqueAddresses.contains(address)) {
				validAddresses = false;
				break;
			}

			parsedAddresses.append(address);
			uniqueAddresses.insert(address);
		}

		if (validAddresses) {
			addresses.insert(hostname, parsedAddresses);
		}
	}

	return addresses;
}
} // namespace

QStringList TunnelList::builtInHostnames() {
	return { QStringLiteral("tunnel-fi.mumble-voip.com"),
			 QStringLiteral("tunnel-fr.mumble-voip.com"),
			 QStringLiteral("tunnel-pl.mumble-voip.com"),
			 QStringLiteral("193.84.2.244"),
			 QStringLiteral("151.80.146.209"),
			 QStringLiteral("151.243.196.13") };
}

bool TunnelList::parse(const QByteArray &document, QStringList &hostnames, QString *error) {
	Configuration configuration;
	if (!parse(document, configuration, error)) {
		return false;
	}

	hostnames = configuration.hostnames;
	return true;
}

bool TunnelList::parse(const QByteArray &document, Configuration &configuration, QString *error) {
	auto fail = [error](const QString &message) {
		if (error) {
			*error = message;
		}
		return false;
	};

	if (document.isEmpty() || document.size() > MaximumDocumentSize) {
		return fail(QStringLiteral("Invalid document size"));
	}

	QJsonParseError parseError;
	const QJsonDocument json = QJsonDocument::fromJson(document, &parseError);
	if (parseError.error != QJsonParseError::NoError || !json.isObject()) {
		return fail(QStringLiteral("Invalid JSON document"));
	}

	const QJsonObject object = json.object();
	if (object.value(QStringLiteral("version")).toInt(-1) != 1 || !object.value(QStringLiteral("tunnels")).isArray()) {
		return fail(QStringLiteral("Unsupported tunnel list format"));
	}

	const QJsonArray array = object.value(QStringLiteral("tunnels")).toArray();
	if (array.size() > MaximumTunnels) {
		return fail(QStringLiteral("Too many tunnels"));
	}

	Configuration parsedConfiguration;
	QSet< QString > uniqueHostnames;
	for (const QJsonValue &value : array) {
		if (!value.isString()) {
			return fail(QStringLiteral("Tunnel hostname is not a string"));
		}

		const QString hostname = value.toString().toLower();
		if (!isValidTunnelEntry(hostname)) {
			return fail(QStringLiteral("Invalid tunnel hostname"));
		}
		if (uniqueHostnames.contains(hostname)) {
			return fail(QStringLiteral("Duplicate tunnel hostname"));
		}

		uniqueHostnames.insert(hostname);
		parsedConfiguration.hostnames.append(hostname);
	}

	QSet< QString > tunnelHostnames;
	for (const QString &hostname : parsedConfiguration.hostnames) {
		if (isValidTunnelHostname(hostname)) {
			tunnelHostnames.insert(hostname);
		}
	}
	parsedConfiguration.directAddresses = parseAddressMap(object.value(QStringLiteral("direct")), {}, true);
	parsedConfiguration.tunnelAddresses =
		parseAddressMap(object.value(QStringLiteral("tunnelIps")), tunnelHostnames, false);
	configuration = parsedConfiguration;
	if (error) {
		error->clear();
	}
	return true;
}

QStringList TunnelList::candidates(const QString &serverHostname, bool enabled, const QStringList &availableHostnames,
								   const QString &defaultHostname, const QStringList &disabledHostnames) {
	if (!enabled || !isSupportedServerHostname(serverHostname)) {
		return {};
	}

	QStringList enabledHostnames;
	QSet< QString > uniqueHostnames;
	QSet< QString > disabled;
	for (const QString &hostname : disabledHostnames) {
		disabled.insert(hostname.toLower());
	}
	const QString normalizedDefaultHostname = defaultHostname.toLower();
	for (const QString &hostname : availableHostnames) {
		const QString normalizedHostname = hostname.toLower();
		if (isValidTunnelEntry(normalizedHostname)
			&& (!disabled.contains(normalizedHostname) || normalizedHostname == normalizedDefaultHostname)
			&& !uniqueHostnames.contains(normalizedHostname)) {
			enabledHostnames.append(normalizedHostname);
			uniqueHostnames.insert(normalizedHostname);
		}
	}

	if (enabledHostnames.isEmpty()) {
		return {};
	}

	QStringList orderedHostnames;
	if (enabledHostnames.contains(normalizedDefaultHostname)) {
		orderedHostnames.append(normalizedDefaultHostname);
	}

	for (const QString &hostname : enabledHostnames) {
		if (hostname != normalizedDefaultHostname) {
			orderedHostnames.append(hostname);
		}
	}

	return orderedHostnames;
}

QStringList TunnelList::orderCandidates(const QStringList &candidates, const QString &defaultHostname,
										const QString &preferredHostname) {
	if (candidates.isEmpty()) {
		return {};
	}

	// The user-selected default tunnel always wins, then the previously
	// successful tunnel, then every other enabled tunnel in list order.
	QStringList orderedHostnames;
	QSet< QString > used;
	const QString normalizedDefaultHostname   = defaultHostname.toLower();
	const QString normalizedPreferredHostname = preferredHostname.toLower();

	if (!normalizedDefaultHostname.isEmpty() && candidates.contains(normalizedDefaultHostname, Qt::CaseInsensitive)) {
		orderedHostnames.append(normalizedDefaultHostname);
		used.insert(normalizedDefaultHostname);
	}

	if (!normalizedPreferredHostname.isEmpty() && candidates.contains(normalizedPreferredHostname, Qt::CaseInsensitive)
		&& !used.contains(normalizedPreferredHostname)) {
		orderedHostnames.append(normalizedPreferredHostname);
		used.insert(normalizedPreferredHostname);
	}

	for (const QString &hostname : candidates) {
		const QString normalizedHostname = hostname.toLower();
		if (!used.contains(normalizedHostname)) {
			orderedHostnames.append(normalizedHostname);
			used.insert(normalizedHostname);
		}
	}

	return orderedHostnames;
}

QStringList TunnelList::connectionOrder(const QString &serverHostname, bool forceTunnel,
										const QStringList &tunnelCandidates) {
	return connectionOrder(serverHostname, forceTunnel, {}, tunnelCandidates, {}, QString());
}

QStringList TunnelList::connectionOrder(const QString &serverHostname, bool forceTunnel,
										const QStringList &serverAddresses, const QStringList &tunnelCandidates,
										const AddressMap &tunnelAddresses, const QString &preferredAddress) {
	QStringList hostnames;
	if (!forceTunnel || !isSupportedServerHostname(serverHostname)) {
		hostnames.append(serverHostname);
	}
	if (!forceTunnel && isSupportedServerHostname(serverHostname)) {
		hostnames.append(orderCandidates(serverAddresses, QString(), preferredAddress));
	}

	for (const QString &candidate : tunnelCandidates) {
		hostnames.append(candidate);
		if (isValidTunnelHostname(candidate)) {
			hostnames.append(orderCandidates(tunnelAddresses.value(normalizedHostname(candidate)), QString(),
											 preferredAddress));
		}
	}

	return hostnames;
}

QString TunnelList::tunnelHostnameForTarget(const QString &target, const QStringList &tunnelCandidates,
												const AddressMap &tunnelAddresses) {
	const QString normalizedTarget = normalizedHostname(target);
	for (const QString &candidate : tunnelCandidates) {
		const QString normalizedCandidate = normalizedHostname(candidate);
		if (normalizedCandidate == normalizedTarget) {
			return candidate;
		}
		if (isValidTunnelHostname(normalizedCandidate)
			&& tunnelAddresses.value(normalizedCandidate).contains(target, Qt::CaseInsensitive)) {
			return candidate;
		}
	}

	return QString();
}

bool TunnelList::isTunnelTarget(const QString &target, const QStringList &tunnelCandidates,
								const AddressMap &tunnelAddresses) {
	return !tunnelHostnameForTarget(target, tunnelCandidates, tunnelAddresses).isEmpty();
}

bool TunnelList::isServerAddress(const QString &target, const QString &serverHostname,
								 const QStringList &serverAddresses) {
	return isSupportedServerHostname(serverHostname) && isIPv4Literal(target)
		   && serverAddresses.contains(target, Qt::CaseInsensitive);
}

QString TunnelList::normalizedHostname(const QString &hostname) {
	QString normalized = hostname.toLower();
	if (normalized.endsWith(QLatin1Char('.'))) {
		normalized.chop(1);
	}
	return normalized;
}

bool TunnelList::isSupportedServerHostname(const QString &hostname) {
	const QString normalized = normalizedHostname(hostname);
	static const QRegularExpression expression(
		QStringLiteral("\\A(?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\\.)+mumble-voip\\.com\\z"));
	return normalized.size() <= 253 && expression.match(normalized).hasMatch();
}

bool TunnelList::isValidTunnelHostname(const QString &hostname) {
	static const QRegularExpression expression(
		QStringLiteral("\\Atunnel-[a-z0-9](?:[a-z0-9-]{0,54}[a-z0-9])?\\.mumble-voip\\.com\\z"));
	return hostname.size() <= 253 && expression.match(hostname).hasMatch();
}

bool TunnelList::isIPv4Literal(const QString &entry) {
	static const QRegularExpression expression(
		QStringLiteral("\\A(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])"
					   "(?:\\.(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])){3}\\z"));
	return expression.match(entry).hasMatch();
}

bool TunnelList::isValidTunnelEntry(const QString &entry) {
	return isValidTunnelHostname(entry) || isIPv4Literal(entry);
}

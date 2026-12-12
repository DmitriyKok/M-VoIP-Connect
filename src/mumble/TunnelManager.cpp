// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "TunnelManager.h"

#include "NetworkConfig.h"
#include "Settings.h"
#include "TunnelList.h"
#include "Global.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QMutexLocker>
#include <QtCore/QSaveFile>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtCore/QVariant>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

namespace {
const QUrl TunnelListUrls[] = {
	QUrl(QStringLiteral("https://raw.githubusercontent.com/DmitriyKok/mumble-voip-client/main/tunnels.json")),
	QUrl(QStringLiteral("https://routesync.mumble-voip.com:13546/tunnels.json"))
};
const QString TunnelListSourceNames[] = { QStringLiteral("GitHub"), QStringLiteral("routesync") };
const int TunnelListSourceCount = sizeof(TunnelListUrls) / sizeof(TunnelListUrls[0]);
const int RequestTimeoutMsec = 20000;
const int MaximumRequestAttempts = 3;
const int InitialRetryDelayMsec   = 1000;

bool isExpectedResponseUrl(const QUrl &url, int sourceIndex) {
	if (url.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) != 0) {
		return false;
	}

	if (sourceIndex == 0) {
		return url.host().compare(QLatin1String("raw.githubusercontent.com"), Qt::CaseInsensitive) == 0
			   && url.port(443) == 443
			   && url.path().compare(QLatin1String("/DmitriyKok/mumble-voip-client/main/tunnels.json"),
									Qt::CaseSensitive)
					  == 0;
	}

	if (sourceIndex == 1) {
		return url.host().compare(QLatin1String("routesync.mumble-voip.com"), Qt::CaseInsensitive) == 0
			   && url.port(-1) == 13546 && url.path().compare(QLatin1String("/tunnels.json"), Qt::CaseInsensitive) == 0;
	}

	return false;
}

bool isTransientNetworkError(QNetworkReply::NetworkError error) {
	switch (error) {
		case QNetworkReply::ConnectionRefusedError:
		case QNetworkReply::RemoteHostClosedError:
		case QNetworkReply::HostNotFoundError:
		case QNetworkReply::TimeoutError:
		case QNetworkReply::TemporaryNetworkFailureError:
		case QNetworkReply::NetworkSessionFailedError:
		case QNetworkReply::UnknownNetworkError:
		case QNetworkReply::ProxyConnectionRefusedError:
		case QNetworkReply::ProxyConnectionClosedError:
		case QNetworkReply::ProxyNotFoundError:
		case QNetworkReply::ProxyTimeoutError:
			return true;
		default:
			return false;
	}
}

bool isTransientHttpStatus(int statusCode) {
	return statusCode == 408 || statusCode == 429 || (statusCode >= 500 && statusCode < 600);
}
} // namespace

TunnelManager::TunnelManager(const QString &cacheFilePath, QObject *parent)
	: QObject(parent), m_cacheFilePath(cacheFilePath) {
	m_hostnames = TunnelList::builtInHostnames();
	loadCache();
}

TunnelManager::~TunnelManager() {
	if (m_reply) {
		m_reply->abort();
	}
}

QStringList TunnelManager::hostnames() const {
	QMutexLocker lock(&m_mutex);
	return m_hostnames;
}

QStringList TunnelManager::directAddressesForServer(const QString &serverHostname) const {
	if (!TunnelList::isSupportedServerHostname(serverHostname)) {
		return {};
	}

	QMutexLocker lock(&m_mutex);
	return m_directAddresses.value(TunnelList::normalizedHostname(serverHostname));
}

TunnelList::AddressMap TunnelManager::tunnelAddresses() const {
	QMutexLocker lock(&m_mutex);
	return m_tunnelAddresses;
}

QStringList TunnelManager::candidatesForServer(const QString &serverHostname, const Settings &settings) const {
	const QStringList availableHostnames = hostnames();
	const bool tunnelsEnabled            = settings.bTunnelFallback || settings.bTunnelForce;
	const QStringList candidates         = TunnelList::candidates(serverHostname, tunnelsEnabled, availableHostnames,
                                                          settings.qsDefaultTunnel, settings.qslDisabledTunnels);
	qInfo(
		"TunnelManager: candidates for %s: fallback %s, force %s, available %d, default %s, disabled %d, selected [%s]",
		qUtf8Printable(serverHostname), settings.bTunnelFallback ? "enabled" : "disabled",
		settings.bTunnelForce ? "enabled" : "disabled", availableHostnames.size(),
		qUtf8Printable(settings.qsDefaultTunnel), settings.qslDisabledTunnels.size(),
		qUtf8Printable(candidates.join(QLatin1String(", "))));
	return candidates;
}

QString TunnelManager::status() const {
	QMutexLocker lock(&m_mutex);
	return m_status;
}

bool TunnelManager::isRefreshing() const {
	return m_isRefreshing;
}

void TunnelManager::refresh() {
	if (m_isRefreshing) {
		setStatus(tr("A tunnel list update is already in progress"));
		return;
	}

	if (!Global::get().nam) {
		setStatus(tr("Could not update the tunnel list; using the last valid list"));
		return;
	}

	m_isRefreshing = true;
	m_sourceIndex  = 0;
	m_attemptCount = 0;
	emit refreshingChanged(true);
	setStatus(tr("Checking for tunnel list updates…"));
	startRequest();
}

void TunnelManager::startRequest() {
	if (!m_isRefreshing) {
		return;
	}
	if (!Global::get().nam) {
		setStatus(tr("Could not update the tunnel list; using the last valid list"));
		finishRefresh();
		return;
	}

	++m_attemptCount;
	const QUrl &requestUrl = TunnelListUrls[m_sourceIndex];
	QNetworkRequest request(requestUrl);
	Network::prepareRequest(request);
	m_reply              = Global::get().nam->get(request);
	QNetworkReply *reply = m_reply;
	qInfo("TunnelManager: requesting tunnel list from %s (source %s, attempt %d/%d)",
		  qUtf8Printable(requestUrl.toString()), qUtf8Printable(TunnelListSourceNames[m_sourceIndex]), m_attemptCount,
		  MaximumRequestAttempts);
	QTimer *timeout = new QTimer(reply);
	timeout->setSingleShot(true);
	connect(timeout, &QTimer::timeout, this, [reply]() {
		reply->setProperty("tunnelListTimedOut", true);
		reply->abort();
	});
	timeout->start(RequestTimeoutMsec);

	connect(reply, &QNetworkReply::downloadProgress, this, [reply](qint64 received, qint64) {
		if (received > TunnelList::MaximumDocumentSize) {
			reply->setProperty("tunnelListTooLarge", true);
			reply->abort();
		}
	});

	connect(reply, &QNetworkReply::finished, this, [this, reply, timeout]() { handleReply(reply, timeout); });
}

void TunnelManager::handleReply(QNetworkReply *reply, QTimer *timeout) {
	timeout->stop();
	if (m_reply == reply) {
		m_reply = nullptr;
	}

	const QVariant statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
	qInfo("TunnelManager: tunnel list request finished: HTTP %d, network error %d (%s), URL %s",
		  statusCode.isValid() ? statusCode.toInt() : 0, static_cast< int >(reply->error()),
		  qUtf8Printable(reply->errorString()), qUtf8Printable(reply->url().toString()));

	if (reply->property("tunnelListTimedOut").toBool()) {
		const QString reason = tr("Tunnel list update timed out after %1 seconds; using the last valid list")
							    .arg(RequestTimeoutMsec / 1000);
		failoverOrFinish(reason, true);
	} else if (reply->property("tunnelListTooLarge").toBool()) {
		failoverOrFinish(tr("Invalid tunnel list received; using the last valid list"), false);
	} else {
		QStringList failures;
		bool retryable = false;
		if (reply->error() != QNetworkReply::NoError) {
			failures << tr("%1 (network error %2)")
						.arg(reply->errorString())
						.arg(static_cast< int >(reply->error()));
			retryable = isTransientNetworkError(reply->error());
		}
		if (!statusCode.isValid()) {
			if (reply->error() == QNetworkReply::NoError) {
				failures << tr("No HTTP status was received");
				retryable = true;
			}
		} else if (statusCode.toInt() != 200) {
			const int code = statusCode.toInt();
			failures << tr("HTTP status %1").arg(code);
			retryable = retryable || isTransientHttpStatus(code);
		}

		const QUrl responseUrl = reply->url();
		if (!isExpectedResponseUrl(responseUrl, m_sourceIndex)) {
			failures << tr("Unexpected response URL: %1").arg(responseUrl.toString());
			retryable = false;
		}

		if (!failures.isEmpty()) {
			const QString reason = tr("Could not update the tunnel list (%1); using the last valid list")
							    .arg(failures.join(QLatin1String("; ")));
			failoverOrFinish(reason, retryable);
		} else {
			const QByteArray document = reply->read(TunnelList::MaximumDocumentSize + 1);
			TunnelList::Configuration configuration;
			QString error;
			if (!TunnelList::parse(document, configuration, &error)) {
				qWarning("TunnelManager: rejected tunnel list: %s", qUtf8Printable(error));
				const QString reason = tr("Invalid tunnel list received; using the last valid list");
				failoverOrFinish(reason, false);
			} else {
				qInfo("TunnelManager: accepted %d tunnel(s), %d server address map(s), and %d tunnel address map(s): [%s]",
					  configuration.hostnames.size(), configuration.directAddresses.size(),
					  configuration.tunnelAddresses.size(), qUtf8Printable(configuration.hostnames.join(QLatin1String(", "))));
				setConfiguration(configuration);
				QDir().mkpath(QFileInfo(m_cacheFilePath).absolutePath());
				QSaveFile cacheFile(m_cacheFilePath);
				if (cacheFile.open(QIODevice::WriteOnly) && cacheFile.write(document) == document.size()
					&& cacheFile.commit()) {
					setStatus(tr("Tunnel list updated"));
				} else {
					qWarning("TunnelManager: failed to save tunnel list cache: %s",
							 qUtf8Printable(cacheFile.errorString()));
					setStatus(tr("Tunnel list updated, but the cache could not be saved"));
				}
				finishRefresh();
			}
		}
	}

	reply->deleteLater();
}

bool TunnelManager::retryRequest(const QString &reason) {
	if (m_attemptCount >= MaximumRequestAttempts) {
		return false;
	}

	const int delayMsec = InitialRetryDelayMsec * (1 << (m_attemptCount - 1));
	qWarning("TunnelManager: source %s attempt %d/%d failed (%s); retrying in %d ms",
			 qUtf8Printable(TunnelListSourceNames[m_sourceIndex]), m_attemptCount, MaximumRequestAttempts,
			 qUtf8Printable(reason), delayMsec);
	setStatus(tr("Retrying tunnel list download (attempt %1 of %2)…")
			   .arg(m_attemptCount + 1)
			   .arg(MaximumRequestAttempts));
	QTimer::singleShot(delayMsec, this, [this]() {
		if (m_isRefreshing) {
			startRequest();
		}
	});
	return true;
}

void TunnelManager::failoverOrFinish(const QString &reason, bool retryable) {
	if (retryable && retryRequest(reason)) {
		return;
	}

	if (m_sourceIndex + 1 < TunnelListSourceCount) {
		const int failedSourceIndex = m_sourceIndex++;
		m_attemptCount             = 0;
		qWarning("TunnelManager: source %s failed (%s); trying %s", qUtf8Printable(TunnelListSourceNames[failedSourceIndex]),
				 qUtf8Printable(reason), qUtf8Printable(TunnelListSourceNames[m_sourceIndex]));
		setStatus(tr("Trying the next tunnel list source…"));
		startRequest();
		return;
	}

	setStatus(reason);
	finishRefresh();
}

void TunnelManager::finishRefresh() {
	if (m_isRefreshing) {
		m_isRefreshing = false;
		emit refreshingChanged(false);
	}
}

void TunnelManager::loadCache() {
	QFile cacheFile(m_cacheFilePath);
	if (cacheFile.open(QIODevice::ReadOnly)) {
		const QByteArray document = cacheFile.read(TunnelList::MaximumDocumentSize + 1);
		TunnelList::Configuration configuration;
		QString error;
		if (TunnelList::parse(document, configuration, &error)) {
			m_hostnames        = configuration.hostnames;
			m_directAddresses = configuration.directAddresses;
			m_tunnelAddresses = configuration.tunnelAddresses;
			qInfo("TunnelManager: loaded %d tunnel(s) and %d address map(s) from cache: [%s]",
				  configuration.hostnames.size(), configuration.directAddresses.size() + configuration.tunnelAddresses.size(),
				  qUtf8Printable(configuration.hostnames.join(QLatin1String(", "))));
			setStatus(tr("Tunnel list cache loaded"));
			return;
		}

		qWarning("TunnelManager: ignored invalid tunnel list cache: %s", qUtf8Printable(error));
	}

	qInfo("TunnelManager: using %d built-in tunnel(s): [%s]", m_hostnames.size(),
		  qUtf8Printable(m_hostnames.join(QLatin1String(", "))));
	setStatus(tr("Using built-in tunnel list"));
}

void TunnelManager::setConfiguration(const TunnelList::Configuration &configuration) {
	bool changed = false;
	{
		QMutexLocker lock(&m_mutex);
		if (m_hostnames != configuration.hostnames || m_directAddresses != configuration.directAddresses
			|| m_tunnelAddresses != configuration.tunnelAddresses) {
			m_hostnames        = configuration.hostnames;
			m_directAddresses = configuration.directAddresses;
			m_tunnelAddresses = configuration.tunnelAddresses;
			changed     = true;
		}
	}

	if (changed) {
		emit hostnamesChanged();
	}
}

void TunnelManager::setStatus(const QString &status) {
	{
		QMutexLocker lock(&m_mutex);
		m_status = status;
	}

	emit statusChanged(status);
}

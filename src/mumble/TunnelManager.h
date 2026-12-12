// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_TUNNELMANAGER_H_
#define MUMBLE_MUMBLE_TUNNELMANAGER_H_

#include <QtCore/QMutex>
#include <QtCore/QObject>
#include <QtCore/QStringList>

#include "TunnelList.h"

class QNetworkReply;
class QTimer;
struct Settings;

class TunnelManager : public QObject {
	Q_OBJECT
	Q_DISABLE_COPY(TunnelManager)

public:
	explicit TunnelManager(const QString &cacheFilePath, QObject *parent = nullptr);
	~TunnelManager() Q_DECL_OVERRIDE;

	QStringList hostnames() const;
	QStringList candidatesForServer(const QString &serverHostname, const Settings &settings) const;
	QStringList directAddressesForServer(const QString &serverHostname) const;
	TunnelList::AddressMap tunnelAddresses() const;
	QString status() const;
	bool isRefreshing() const;

public slots:
	void refresh();

signals:
	void hostnamesChanged();
	void statusChanged(const QString &status);
	void refreshingChanged(bool refreshing);

private:
	void startRequest();
	void handleReply(QNetworkReply *reply, QTimer *timeout);
	bool retryRequest(const QString &reason);
	void failoverOrFinish(const QString &reason, bool retryable);
	void finishRefresh();
	void loadCache();
	void setConfiguration(const TunnelList::Configuration &configuration);
	void setStatus(const QString &status);

	QString m_cacheFilePath;
	mutable QMutex m_mutex;
	QStringList m_hostnames;
	TunnelList::AddressMap m_directAddresses;
	TunnelList::AddressMap m_tunnelAddresses;
	QString m_status;
	QNetworkReply *m_reply = nullptr;
	bool m_isRefreshing = false;
	int m_sourceIndex = 0;
	int m_attemptCount = 0;
};

#endif // MUMBLE_MUMBLE_TUNNELMANAGER_H_

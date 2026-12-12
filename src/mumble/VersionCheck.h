// Copyright 2007-2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_VERSIONCHECK_H_
#define MUMBLE_MUMBLE_VERSIONCHECK_H_

#include <QtCore/QObject>
#include <QtCore/QUrl>

class QNetworkReply;

class VersionCheck : public QObject {
private:
	Q_OBJECT
	Q_DISABLE_COPY(VersionCheck)

	bool m_autoCheck;
	int m_redirectsRemaining;
	QNetworkReply *m_reply;

	void requestManifest(const QUrl &url);
	void requestFinished(QNetworkReply *reply);
	void reportFailure();

public:
	VersionCheck(bool autocheck, QObject *parent = nullptr);
};

#endif

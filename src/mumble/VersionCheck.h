// Copyright 2007-2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_VERSIONCHECK_H_
#define MUMBLE_MUMBLE_VERSIONCHECK_H_

#include "Version.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QObject>
#include <QtCore/QUrl>

#include <memory>

class QNetworkReply;
class QProgressDialog;
class QSaveFile;

class VersionCheck : public QObject {
private:
	Q_OBJECT
	Q_DISABLE_COPY(VersionCheck)

	bool m_autoCheck;
	int m_redirectsRemaining;
	QNetworkReply *m_reply;
	QProgressDialog *m_progressDialog;
	std::unique_ptr< QSaveFile > m_downloadFile;
	QCryptographicHash m_downloadHash;
	Version::full_t m_downloadVersion;
	QByteArray m_expectedSha256;
	QUrl m_downloadRequestUrl;
	QString m_downloadPath;
	QString m_downloadWriteError;
	qint64 m_downloadedBytes;
	bool m_downloadCanceled;
	bool m_downloadTooLarge;
	bool m_downloadInvalidUrl;

	void requestManifest(const QUrl &url);
	void requestFinished(QNetworkReply *reply);
	void startInstallerDownload(Version::full_t version, const QByteArray &sha256);
	bool prepareDownloadFile(Version::full_t version);
	void requestInstallerDownload(const QUrl &url);
	void receiveInstallerData(QNetworkReply *reply);
	void installerRequestFinished(QNetworkReply *reply);
	void updateDownloadProgress(qint64 received, qint64 total);
	void cancelInstallerDownload();
	void finishInstallerDownload();
	void failInstallerDownload(const QString &reason);
	void cleanupInstallerDownload();
	void showDownloadedInstaller();
	void runDownloadedInstaller();
	void reportFailure();

public:
	VersionCheck(bool autocheck, QObject *parent = nullptr);
	~VersionCheck() Q_DECL_OVERRIDE;
};

#endif

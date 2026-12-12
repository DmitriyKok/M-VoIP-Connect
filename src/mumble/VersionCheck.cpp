// Copyright 2007-2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "VersionCheck.h"

#include "Global.h"
#include "MainWindow.h"
#include "UpdateManifest.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>
#include <QtCore/QVariant>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QProgressDialog>
#include <QtWidgets/QPushButton>

#include <QtGui/QDesktopServices>

namespace {
constexpr int MAX_REDIRECTS          = 4;
constexpr qint64 MAX_MANIFEST_SIZE   = 16 * 1024;
constexpr qint64 MAX_INSTALLER_SIZE  = 256 * 1024 * 1024;
constexpr int PROGRESS_RANGE         = 1000;
} // namespace

VersionCheck::VersionCheck(bool autocheck, QObject *parent)
	: QObject(parent), m_autoCheck(autocheck), m_redirectsRemaining(MAX_REDIRECTS), m_reply(nullptr),
	  m_progressDialog(nullptr), m_downloadFile(), m_downloadHash(QCryptographicHash::Sha256),
	  m_downloadVersion(Version::UNKNOWN), m_downloadedBytes(0), m_downloadCanceled(false),
	  m_downloadTooLarge(false), m_downloadInvalidUrl(false) {
	requestManifest(UpdateManifest::latestManifestUrl());
}

VersionCheck::~VersionCheck() {
	if (m_reply) {
		disconnect(m_reply, nullptr, this, nullptr);
		m_reply->abort();
		m_reply->deleteLater();
		m_reply = nullptr;
	}
	if (m_downloadFile) {
		m_downloadFile->cancelWriting();
	}
	if (m_progressDialog) {
		delete m_progressDialog;
	}
}

void VersionCheck::requestManifest(const QUrl &url) {
	if (!Global::get().nam || !UpdateManifest::isAllowedManifestRedirect(url)) {
		reportFailure();
		deleteLater();
		return;
	}

	QNetworkRequest request(url);
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
	request.setRawHeader(QByteArrayLiteral("Accept"), QByteArrayLiteral("application/json"));

	m_reply = Global::get().nam->get(request);
	connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64) {
		if (received > MAX_MANIFEST_SIZE && m_reply) {
			m_reply->abort();
		}
	});
	connect(m_reply, &QNetworkReply::finished, this, [this]() {
		if (m_reply) {
			requestFinished(m_reply);
		}
	});
}

void VersionCheck::requestFinished(QNetworkReply *reply) {
	Q_ASSERT(reply == m_reply);
	const QUrl replyUrl = reply->url();
	const QVariant statusAttribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
	const int statusCode = statusAttribute.isValid() ? statusAttribute.toInt() : 0;
	const QUrl redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
	const QNetworkReply::NetworkError networkError = reply->error();
	const QByteArray data = reply->readAll();
	reply->deleteLater();
	m_reply = nullptr;

	if (statusCode >= 300 && statusCode < 400 && redirectTarget.isValid()) {
		const QUrl resolvedRedirect = replyUrl.resolved(redirectTarget);
		if (m_redirectsRemaining > 0 && UpdateManifest::isAllowedManifestRedirect(resolvedRedirect)) {
			--m_redirectsRemaining;
			requestManifest(resolvedRedirect);
		} else {
			reportFailure();
			deleteLater();
		}
		return;
	}

	if (networkError != QNetworkReply::NoError || statusCode != 200 || data.size() > MAX_MANIFEST_SIZE) {
		reportFailure();
		deleteLater();
		return;
	}

	Version::full_t latestVersion = Version::UNKNOWN;
	QByteArray sha256;
	if (!UpdateManifest::parse(data, latestVersion, sha256)) {
		reportFailure();
		deleteLater();
		return;
	}

	if (latestVersion <= Version::get()) {
		if (!m_autoCheck) {
			QMessageBox::information(Global::get().mw, tr("Mumble VoIP updates"),
									tr("You are using the latest version of Mumble VoIP (%1).")
										.arg(Version::toString(Version::get())));
		}
		deleteLater();
		return;
	}

#if defined(Q_OS_WIN) && (defined(_M_X64) || defined(__x86_64__))
	QMessageBox messageBox(QMessageBox::Information, tr("Mumble VoIP update available"),
						tr("A newer version of Mumble VoIP is available: %1. You are using version %2.")
							.arg(Version::toString(latestVersion), Version::toString(Version::get())),
						QMessageBox::NoButton, Global::get().mw);
	QPushButton *downloadButton = messageBox.addButton(tr("Download update"), QMessageBox::AcceptRole);
	messageBox.addButton(QMessageBox::Close);
	messageBox.exec();

	if (messageBox.clickedButton() == downloadButton) {
		startInstallerDownload(latestVersion, sha256);
	} else {
		deleteLater();
	}
#else
	QMessageBox messageBox(QMessageBox::Information, tr("Mumble VoIP update available"),
						tr("A newer version of Mumble VoIP is available: %1. You are using version %2.")
							.arg(Version::toString(latestVersion), Version::toString(Version::get())),
						QMessageBox::NoButton, Global::get().mw);
	QPushButton *openReleaseButton = messageBox.addButton(tr("Open release page"), QMessageBox::AcceptRole);
	messageBox.addButton(QMessageBox::Close);
	messageBox.exec();
	if (messageBox.clickedButton() == openReleaseButton) {
		QDesktopServices::openUrl(UpdateManifest::releasePageUrl(latestVersion));
	}
	deleteLater();
#endif
}

void VersionCheck::startInstallerDownload(Version::full_t version, const QByteArray &sha256) {
	if (!Global::get().nam) {
		failInstallerDownload(tr("The update service is not available."));
		return;
	}

	m_downloadVersion         = version;
	m_expectedSha256          = sha256;
	m_redirectsRemaining      = MAX_REDIRECTS;
	m_downloadedBytes         = 0;
	m_downloadCanceled        = false;
	m_downloadTooLarge        = false;
	m_downloadInvalidUrl      = false;
	m_downloadWriteError.clear();
	m_downloadHash.reset();

	if (!prepareDownloadFile(version)) {
		failInstallerDownload(tr("Could not create a file for the update in the local or temporary folder."));
		return;
	}

	m_progressDialog = new QProgressDialog(tr("Downloading Mumble VoIP update…"), tr("Cancel download"), 0, 0,
											Global::get().mw);
	m_progressDialog->setWindowTitle(tr("Downloading update"));
	m_progressDialog->setWindowModality(Qt::WindowModal);
	m_progressDialog->setMinimumDuration(0);
	m_progressDialog->setAutoClose(false);
	m_progressDialog->setAutoReset(false);
	connect(m_progressDialog, &QProgressDialog::canceled, this, &VersionCheck::cancelInstallerDownload);
	m_progressDialog->show();

	requestInstallerDownload(UpdateManifest::installerDownloadUrl(version));
}

bool VersionCheck::prepareDownloadFile(Version::full_t version) {
	const QString fileName = QStringLiteral("mumble_client-%1-x64.exe").arg(Version::toString(version));
	const QString localDataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
	const QString temporaryPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
	QStringList updateDirectories;
	if (!localDataPath.isEmpty()) {
		updateDirectories << QDir(localDataPath).filePath(QStringLiteral("updates"));
	}
	if (!temporaryPath.isEmpty()) {
		updateDirectories << QDir(temporaryPath).filePath(QStringLiteral("Mumble/updates"));
	}

	for (const QString &directory : updateDirectories) {
		if (!QDir().mkpath(directory)) {
			continue;
		}

		const QString path = QDir(directory).filePath(fileName);
		std::unique_ptr< QSaveFile > file(new QSaveFile(path));
		file->setDirectWriteFallback(false);
		if (file->open(QIODevice::WriteOnly)) {
			m_downloadPath = path;
			m_downloadFile = std::move(file);
			return true;
		}
		qWarning("VersionCheck: unable to write update to %s: %s", qUtf8Printable(path),
				 qUtf8Printable(file->errorString()));
	}

	return false;
}

void VersionCheck::requestInstallerDownload(const QUrl &url) {
	if (!Global::get().nam || !UpdateManifest::isAllowedInstallerRedirect(url, m_downloadVersion)) {
		m_downloadInvalidUrl = true;
		failInstallerDownload(tr("The installer download URL was not allowed."));
		return;
	}

	m_downloadRequestUrl = url;
	QNetworkRequest request(url);
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
	request.setRawHeader(QByteArrayLiteral("Accept"), QByteArrayLiteral("application/octet-stream"));

	m_reply = Global::get().nam->get(request);
	QNetworkReply *reply = m_reply;
	connect(reply, &QNetworkReply::metaDataChanged, this, [this, reply]() {
		if (reply != m_reply) {
			return;
		}
		const QVariant statusAttribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
		if (!statusAttribute.isValid() || statusAttribute.toInt() != 200) {
			return;
		}

		bool sizeOK = false;
		const qint64 contentLength = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong(&sizeOK);
		if (sizeOK && contentLength > MAX_INSTALLER_SIZE) {
			m_downloadTooLarge = true;
			reply->abort();
			return;
		}
		if (sizeOK && contentLength > 0) {
			if (m_progressDialog) {
				m_progressDialog->setRange(0, PROGRESS_RANGE);
			}
		}
	});
	connect(reply, &QIODevice::readyRead, this, [this, reply]() { receiveInstallerData(reply); });
	connect(reply, &QNetworkReply::downloadProgress, this,
			[this, reply](qint64 received, qint64 total) {
				if (reply == m_reply) {
					updateDownloadProgress(received, total);
				}
			});
	connect(reply, &QNetworkReply::finished, this, [this, reply]() { installerRequestFinished(reply); });
}

void VersionCheck::receiveInstallerData(QNetworkReply *reply) {
	if (reply != m_reply || !m_downloadFile || m_downloadTooLarge || m_downloadInvalidUrl) {
		return;
	}

	const QVariant statusAttribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
	if (!statusAttribute.isValid() || statusAttribute.toInt() != 200) {
		return;
	}
	if (!UpdateManifest::isAllowedInstallerRedirect(m_downloadRequestUrl, m_downloadVersion)) {
		m_downloadInvalidUrl = true;
		reply->abort();
		return;
	}

	const QByteArray data = reply->readAll();
	if (data.isEmpty()) {
		return;
	}
	if (data.size() > MAX_INSTALLER_SIZE - m_downloadedBytes) {
		m_downloadTooLarge = true;
		reply->abort();
		return;
	}

	if (m_downloadFile->write(data) != data.size()) {
		m_downloadWriteError = m_downloadFile->errorString();
		reply->abort();
		return;
	}
	m_downloadHash.addData(data);
	m_downloadedBytes += data.size();
}

void VersionCheck::installerRequestFinished(QNetworkReply *reply) {
	if (reply != m_reply) {
		return;
	}

	const QVariant statusAttribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
	const int statusCode = statusAttribute.isValid() ? statusAttribute.toInt() : 0;
	const QUrl redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
	const QNetworkReply::NetworkError networkError = reply->error();
	const QString networkErrorString = reply->errorString();
	const QUrl requestUrl = m_downloadRequestUrl;

	if (statusCode == 200 && networkError == QNetworkReply::NoError) {
		receiveInstallerData(reply);
	}

	reply->deleteLater();
	m_reply = nullptr;

	if (m_downloadCanceled) {
		cleanupInstallerDownload();
		if (Global::get().mw) {
			QMessageBox::information(Global::get().mw, tr("Download cancelled"), tr("The update download was cancelled."));
		}
		deleteLater();
		return;
	}

	if (statusCode >= 300 && statusCode < 400 && redirectTarget.isValid()) {
		const QUrl resolvedRedirect = requestUrl.resolved(redirectTarget);
		if (m_redirectsRemaining > 0
			&& UpdateManifest::isAllowedInstallerRedirect(resolvedRedirect, m_downloadVersion)) {
			--m_redirectsRemaining;
			requestInstallerDownload(resolvedRedirect);
		} else {
			failInstallerDownload(tr("The server redirected the installer download to an untrusted address."));
		}
		return;
	}

	if (m_downloadTooLarge) {
		failInstallerDownload(tr("The installer is larger than the allowed download limit."));
		return;
	}
	if (m_downloadInvalidUrl) {
		failInstallerDownload(tr("The installer download URL was not allowed."));
		return;
	}
	if (!m_downloadWriteError.isEmpty()) {
		failInstallerDownload(tr("Could not write the downloaded installer: %1").arg(m_downloadWriteError));
		return;
	}
	if (networkError != QNetworkReply::NoError) {
		failInstallerDownload(tr("The installer download failed: %1").arg(networkErrorString));
		return;
	}
	if (statusCode != 200) {
		failInstallerDownload(tr("The installer server returned HTTP status %1.").arg(statusCode));
		return;
	}
	if (!UpdateManifest::isAllowedInstallerRedirect(requestUrl, m_downloadVersion)) {
		failInstallerDownload(tr("The installer download URL was not allowed."));
		return;
	}

	finishInstallerDownload();
}

void VersionCheck::updateDownloadProgress(qint64 received, qint64 total) {
	if ((received > MAX_INSTALLER_SIZE || total > MAX_INSTALLER_SIZE) && m_reply) {
		m_downloadTooLarge = true;
		m_reply->abort();
		return;
	}
	if (!m_progressDialog || total <= 0) {
		return;
	}

	m_progressDialog->setRange(0, PROGRESS_RANGE);
	const qint64 boundedReceived = qMin(received, total);
	const int progress = static_cast< int >((boundedReceived * PROGRESS_RANGE) / total);
	m_progressDialog->setValue(progress);
}

void VersionCheck::cancelInstallerDownload() {
	if (m_reply) {
		m_downloadCanceled = true;
		m_reply->abort();
	}
}

void VersionCheck::finishInstallerDownload() {
	const QByteArray actualSha256 = m_downloadHash.result().toHex();
	if (actualSha256.compare(m_expectedSha256, Qt::CaseInsensitive) != 0) {
		failInstallerDownload(
			tr("The downloaded installer failed its SHA-256 check. The incomplete or invalid file was discarded."));
		return;
	}

	if (!m_downloadFile || !m_downloadFile->commit()) {
		const QString error = m_downloadFile ? m_downloadFile->errorString() : QString();
		failInstallerDownload(tr("Could not save the verified installer: %1").arg(error));
		return;
	}
	m_downloadFile.reset();
	if (m_progressDialog) {
		m_progressDialog->hide();
		m_progressDialog->deleteLater();
		m_progressDialog = nullptr;
	}

	showDownloadedInstaller();
	deleteLater();
}

void VersionCheck::failInstallerDownload(const QString &reason) {
	cleanupInstallerDownload();
	if (Global::get().mw) {
		QMessageBox::warning(Global::get().mw, tr("Mumble VoIP update"), reason);
	}
	deleteLater();
}

void VersionCheck::cleanupInstallerDownload() {
	if (m_progressDialog) {
		m_progressDialog->hide();
		m_progressDialog->deleteLater();
		m_progressDialog = nullptr;
	}
	if (m_downloadFile) {
		m_downloadFile->cancelWriting();
		m_downloadFile.reset();
	}
}

void VersionCheck::showDownloadedInstaller() {
	QMessageBox messageBox(QMessageBox::Information, tr("Update downloaded"),
						tr("The installer for Mumble VoIP %1 has been downloaded and verified.")
							.arg(Version::toString(m_downloadVersion)),
						QMessageBox::NoButton, Global::get().mw);
	QPushButton *runButton = messageBox.addButton(tr("Run installer"), QMessageBox::AcceptRole);
	QPushButton *openFolderButton = messageBox.addButton(tr("Open folder"), QMessageBox::ActionRole);
	messageBox.addButton(QMessageBox::Close);
	messageBox.exec();

	if (messageBox.clickedButton() == runButton) {
		runDownloadedInstaller();
	} else if (messageBox.clickedButton() == openFolderButton) {
		const QUrl folderUrl = QUrl::fromLocalFile(QFileInfo(m_downloadPath).absolutePath());
		if (!QDesktopServices::openUrl(folderUrl) && Global::get().mw) {
			QMessageBox::warning(Global::get().mw, tr("Mumble VoIP update"),
							 tr("Could not open the folder containing the downloaded installer."));
		}
	}
}

void VersionCheck::runDownloadedInstaller() {
	QMessageBox confirmation(QMessageBox::Warning, tr("Run installer"),
							 tr("The verified installer will be started. Windows may ask for administrator permission. Continue?"),
							 QMessageBox::NoButton, Global::get().mw);
	QPushButton *runButton = confirmation.addButton(tr("Run installer"), QMessageBox::AcceptRole);
	confirmation.addButton(QMessageBox::Cancel);
	confirmation.exec();
	if (confirmation.clickedButton() != runButton) {
		return;
	}

	if (!QProcess::startDetached(m_downloadPath, QStringList(), QFileInfo(m_downloadPath).absolutePath())
		&& Global::get().mw) {
		QMessageBox::warning(Global::get().mw, tr("Mumble VoIP update"),
						 tr("Could not start the installer. You can open its folder and run it manually."));
	}
}

void VersionCheck::reportFailure() {
	if (!m_autoCheck && Global::get().mw) {
		QMessageBox::warning(Global::get().mw, tr("Mumble VoIP update check"),
							 tr("Could not retrieve valid update information from the Mumble VoIP release repository."));
	}
}

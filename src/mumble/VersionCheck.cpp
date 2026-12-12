// Copyright 2007-2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "VersionCheck.h"

#include "Global.h"
#include "MainWindow.h"
#include "UpdateManifest.h"

#include <QtCore/QDebug>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QtWidgets/QMessageBox>

#include <QtGui/QDesktopServices>
#include <QtWidgets/QPushButton>

namespace {
constexpr int MAX_REDIRECTS       = 4;
constexpr qint64 MAX_MANIFEST_SIZE = 16 * 1024;
} // namespace

VersionCheck::VersionCheck(bool autocheck, QObject *parent)
	: QObject(parent), m_autoCheck(autocheck), m_redirectsRemaining(MAX_REDIRECTS), m_reply(nullptr) {
	requestManifest(UpdateManifest::latestManifestUrl());
}

void VersionCheck::requestManifest(const QUrl &url) {
	if (!Global::get().nam || !UpdateManifest::isAllowedRedirect(url)) {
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
		if (m_redirectsRemaining > 0 && UpdateManifest::isAllowedRedirect(resolvedRedirect)) {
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
	QUrl releaseUrl;
	if (!UpdateManifest::parse(data, latestVersion, releaseUrl)) {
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

	QMessageBox messageBox(QMessageBox::Information, tr("Mumble VoIP update available"),
						tr("A newer version of Mumble VoIP is available: %1. You are using version %2.")
							.arg(Version::toString(latestVersion), Version::toString(Version::get())),
						QMessageBox::NoButton, Global::get().mw);
	QPushButton *openReleaseButton = messageBox.addButton(tr("Open release page"), QMessageBox::AcceptRole);
	messageBox.addButton(QMessageBox::Close);
	messageBox.exec();

	if (messageBox.clickedButton() == openReleaseButton) {
		QDesktopServices::openUrl(releaseUrl);
	}

	deleteLater();
}

void VersionCheck::reportFailure() {
	if (!m_autoCheck && Global::get().mw) {
		QMessageBox::warning(Global::get().mw, tr("Mumble VoIP update check"),
							 tr("Could not retrieve valid update information from the Mumble VoIP release repository."));
	}
}

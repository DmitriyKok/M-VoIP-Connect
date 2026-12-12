// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#include "TunnelConfig.h"

#include "Database.h"
#include "TunnelManager.h"
#include "Global.h"

#include <QtCore/QSignalBlocker>
#include <QtGui/QIcon>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QListWidgetItem>
#include <QtWidgets/QPushButton>

const QString TunnelConfig::name = QLatin1String("TunnelConfig");

static ConfigWidget *TunnelConfigNew(Settings &settings) {
	return new TunnelConfig(settings);
}

static ConfigRegistrar registrarTunnelConfig(1310, TunnelConfigNew);

TunnelConfig::TunnelConfig(Settings &settings) : ConfigWidget(settings) {
	setupUi(this);

	connect(qcbEnableFallback, &QCheckBox::toggled, this, [this]() { updateTunnelControls(); });
	connect(qcbForceTunnel, &QCheckBox::toggled, this, [this]() { updateTunnelControls(); });
	connect(qpbRefresh, &QPushButton::clicked, this, []() {
		if (Global::get().tunnelManager) {
			Global::get().tunnelManager->refresh();
		}
	});
	connect(qpbForgetTunnel, &QPushButton::clicked, this, [this]() {
		if (Global::get().db) {
			Global::get().db->clearPreferredTunnels();
			qlStatus->setText(tr("Forgot saved tunnel routes"));
		}
	});
	connect(qcbDefaultTunnel, QOverload< int >::of(&QComboBox::currentIndexChanged), this, [this](int) {
		// Selecting a default tunnel enables it automatically.
		const QString defaultHostname = qcbDefaultTunnel->currentData().toString();
		for (int index = 0; index < qlwTunnels->count(); ++index) {
			QListWidgetItem *item = qlwTunnels->item(index);
			if (item->data(Qt::UserRole).toString().compare(defaultHostname, Qt::CaseInsensitive) == 0) {
				item->setCheckState(Qt::Checked);
				break;
			}
		}
	});
	connect(qlwTunnels, &QListWidget::itemChanged, this, [this](QListWidgetItem *item) {
		if (item->checkState() != Qt::Unchecked) {
			return;
		}

		// A tunnel selected as the default cannot be disabled at the same time.
		const QString defaultHostname = qcbDefaultTunnel->currentData().toString();
		if (item->data(Qt::UserRole).toString().compare(defaultHostname, Qt::CaseInsensitive) == 0) {
			item->setCheckState(Qt::Checked);
		}
	});

	if (Global::get().tunnelManager) {
		connect(Global::get().tunnelManager, &TunnelManager::refreshingChanged, qpbRefresh, &QWidget::setDisabled);
		connect(Global::get().tunnelManager, &TunnelManager::hostnamesChanged, this, [this]() {
			const QStringList disabledHostnames = disabledHostnamesFromUi();
			const QString defaultHostname       = qcbDefaultTunnel->currentData().toString();
			populateTunnelLists(disabledHostnames, defaultHostname);
		});
		connect(Global::get().tunnelManager, &TunnelManager::statusChanged, qlStatus, &QLabel::setText);
		qlStatus->setText(Global::get().tunnelManager->status());
		qpbRefresh->setEnabled(!Global::get().tunnelManager->isRefreshing());
	}
}

QString TunnelConfig::title() const {
	return tr("Tunnels");
}

const QString &TunnelConfig::getName() const {
	return TunnelConfig::name;
}

QIcon TunnelConfig::icon() const {
	return QIcon(QLatin1String("skin:config_network.png"));
}

void TunnelConfig::save() const {
	s.bTunnelFallback    = qcbEnableFallback->isChecked();
	s.bTunnelForce       = qcbForceTunnel->isChecked();
	s.qslDisabledTunnels = disabledHostnamesFromUi();

	const QString defaultHostname = qcbDefaultTunnel->currentData().toString();
	if (!defaultHostname.isEmpty()) {
		s.qsDefaultTunnel = defaultHostname;
	}
}

void TunnelConfig::load(const Settings &settings) {
	loadCheckBox(qcbEnableFallback, settings.bTunnelFallback);
	loadCheckBox(qcbForceTunnel, settings.bTunnelForce);
	m_disabledHostnames = settings.qslDisabledTunnels;
	populateTunnelLists(m_disabledHostnames, settings.qsDefaultTunnel);
}

void TunnelConfig::populateTunnelLists(const QStringList &disabledHostnames, const QString &defaultHostname) {
	QStringList hostnames;
	if (Global::get().tunnelManager) {
		hostnames = Global::get().tunnelManager->hostnames();
	}

	const QSignalBlocker blocker(qcbDefaultTunnel);
	qlwTunnels->clear();
	qcbDefaultTunnel->clear();

	for (const QString &hostname : hostnames) {
		QListWidgetItem *item = new QListWidgetItem(hostname, qlwTunnels);
		item->setData(Qt::UserRole, hostname);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(disabledHostnames.contains(hostname) ? Qt::Unchecked : Qt::Checked);
		qcbDefaultTunnel->addItem(hostname, hostname);
	}

	int defaultIndex = qcbDefaultTunnel->findData(defaultHostname);
	if (defaultIndex < 0 && qcbDefaultTunnel->count() > 0) {
		defaultIndex = 0;
	}
	qcbDefaultTunnel->setCurrentIndex(defaultIndex);
	const QString selectedDefault = qcbDefaultTunnel->currentData().toString();
	for (int index = 0; index < qlwTunnels->count(); ++index) {
		QListWidgetItem *item = qlwTunnels->item(index);
		if (item->data(Qt::UserRole).toString().compare(selectedDefault, Qt::CaseInsensitive) == 0) {
			item->setCheckState(Qt::Checked);
			break;
		}
	}
	updateTunnelControls();
}

void TunnelConfig::updateTunnelControls() {
	const bool tunnelsEnabled = qcbEnableFallback->isChecked() || qcbForceTunnel->isChecked();
	qlwTunnels->setEnabled(tunnelsEnabled);
	qcbDefaultTunnel->setEnabled(tunnelsEnabled && qcbDefaultTunnel->count() > 0);
}

QStringList TunnelConfig::disabledHostnamesFromUi() const {
	QStringList disabledHostnames = m_disabledHostnames;
	for (int index = 0; index < qlwTunnels->count(); ++index) {
		QListWidgetItem *item  = qlwTunnels->item(index);
		const QString hostname = item->data(Qt::UserRole).toString();
		if (item->checkState() == Qt::Checked) {
			disabledHostnames.removeAll(hostname);
		} else if (!disabledHostnames.contains(hostname)) {
			disabledHostnames.append(hostname);
		}
	}
	return disabledHostnames;
}

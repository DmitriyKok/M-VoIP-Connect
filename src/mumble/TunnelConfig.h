// Copyright 2026 The Mumble Developers. All rights reserved.
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file at the root of the
// Mumble source tree or at <https://www.mumble.info/LICENSE>.

#ifndef MUMBLE_MUMBLE_TUNNELCONFIG_H_
#define MUMBLE_MUMBLE_TUNNELCONFIG_H_

#include "ConfigDialog.h"
#include "ui_TunnelConfig.h"

class TunnelConfig : public ConfigWidget, Ui::TunnelConfig {
	Q_OBJECT
	Q_DISABLE_COPY(TunnelConfig)

public:
	static const QString name;
	TunnelConfig(Settings &settings);
	QString title() const Q_DECL_OVERRIDE;
	const QString &getName() const Q_DECL_OVERRIDE;
	QIcon icon() const Q_DECL_OVERRIDE;
	void save() const Q_DECL_OVERRIDE;
	void load(const Settings &settings) Q_DECL_OVERRIDE;

private:
	void populateTunnelLists(const QStringList &disabledHostnames, const QString &defaultHostname);
	void updateTunnelControls();
	QStringList disabledHostnamesFromUi() const;

	QStringList m_disabledHostnames;
};

#endif // MUMBLE_MUMBLE_TUNNELCONFIG_H_

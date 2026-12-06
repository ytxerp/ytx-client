/*
 * Copyright (C) 2023 YTX
 *
 * This file is part of YTX.
 *
 * YTX is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YTX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YTX. If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QSettings>

#include "enum/authenum.h"

namespace Ui {
class AuthDialog;
}

class AuthDialog final : public QDialog {
    Q_OBJECT

public:
    explicit AuthDialog(const QSharedPointer<QSettings>& local_settings, QWidget* parent = nullptr);
    ~AuthDialog() override;

public slots:
    void RRegisterResult(RegisterOutcome code);

    void RLoginAllow();
    void RLoginDeny(LoginOutcome code);

private slots:
    void on_pushButtonLogin_clicked();
    void RRegisterDialog();
    void RLoginDialog();

    void on_pushButtonRegister_clicked();
    void on_checkBoxPrivacy_checkStateChanged(const Qt::CheckState& arg1);
    void on_checkBoxTerms_checkStateChanged(const Qt::CheckState& arg1);
    void ROpenPrivacyHtml();
    void ROpenTermsHtml();

private:
    void InitConnect();
    void InitDialog();
    void SyncLoginInfo();
    void CreateAction(QLineEdit* line_edit);

    bool ValidateEmail(const QString& email);
    bool ValidatePassword(const QString& password);

private:
    Ui::AuthDialog* ui;
    QSharedPointer<QSettings> local_settings_ {};
};

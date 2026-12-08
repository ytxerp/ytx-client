#include "preferences.h"

#include <QCompleter>
#include <QDir>
#include <QFileDialog>
#include <QPrinterInfo>
#include <QStandardPaths>

#include "component/constant.h"
#include "component/constantint.h"
#include "component/constantstring.h"
#include "component/signalblocker.h"
#include "ui_preferences.h"

Preferences::Preferences(SectionContext* sc, CAppConfig& app, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::Preferences)
    , app_ { app }
    , section_ { sc->section_config }
    , shared_ { sc->shared_config }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    InitStringList();
    InitDialog(sc->info.unit_model, sc->section);
    InitConnect();
    InitData();
    InitText(sc->section);
}

Preferences::~Preferences() { delete ui; }

void Preferences::InitDialog(UnitModel* unit_model, Section section)
{
    ui->listWidget->setCurrentRow(0);
    ui->stackedWidget->setCurrentIndex(0);
    ui->pBtnOk->setDefault(true);

    this->setWindowTitle(tr("Preferences"));
    this->setMinimumSize(800, 600);

    InitCombo(ui->comboDateFormat, date_format_list_);
    InitCombo(ui->comboLanguage, language_list_);
    InitCombo(ui->comboSeparator, separator_list_);
    InitCombo(ui->comboTheme, theme_list_);

    ui->comboDefaultUnit->setModel(unit_model);

    if (section == Section::kPartner) {
        ui->spinQuantityDecimal->setHidden(true);
        ui->labelQuantityDecimal->setHidden(true);
    }

    ui->comboPrinter->addItem(QString());
    const auto& printers { QPrinterInfo::availablePrinters() };

    for (const QPrinterInfo& printer : printers) {
        ui->comboPrinter->addItem(printer.printerName());
    }
}

void Preferences::InitCombo(QComboBox* combo, CStringList& list) { combo->addItems(list); }

void Preferences::InitConnect() { connect(ui->pBtnOk, &QPushButton::clicked, this, &Preferences::on_pBtnApply_clicked); }

void Preferences::InitData()
{
    InitComboData(ui->comboTheme, app_.theme);
    InitComboData(ui->comboLanguage, app_.language);
    InitComboData(ui->comboSeparator, app_.separator);
    InitComboData(ui->comboPrinter, app_.printer);

    ui->lineCompany->setText(app_.company);
    ui->chkBoxDeleteConfirm->setChecked(app_.delete_confirm);

    InitComboData(ui->comboDateFormat, section_.date_format);
    ui->spinAmountDecimal->setValue(section_.amount_decimal);
    ui->spinRateDecimal->setValue(section_.rate_decimal);
    ui->spinQuantityDecimal->setValue(section_.quantity_decimal);

    InitComboData(ui->comboDefaultUnit, shared_.default_unit);
    ui->pBtnDocumentDir->setText(shared_.document_dir);

    ui->spinAmountDecimal->setMaximum(numeric_const::kDecimalPlaces4);
    ui->spinRateDecimal->setMaximum(numeric_const::kDecimalPlaces8);
    ui->spinQuantityDecimal->setMaximum(numeric_const::kDecimalPlaces8);
}

void Preferences::InitComboData(QComboBox* combo, QUuid value)
{
    int item_index { combo->findData(value) };
    combo->setCurrentIndex(item_index);
}

void Preferences::InitComboData(QComboBox* combo, int value)
{
    int item_index { combo->findData(value) };
    combo->setCurrentIndex(item_index);
}

void Preferences::InitComboData(QComboBox* combo, CString& string)
{
    int item_index { combo->findText(string) };
    combo->setCurrentIndex(item_index);
}

void Preferences::InitStringList()
{
    language_list_.emplaceBack(kEnUS);
    language_list_.emplaceBack(kZhCN);

    separator_list_.emplaceBack(kDash);
    separator_list_.emplaceBack(kColon);
    separator_list_.emplaceBack(kSlash);

    theme_list_.emplaceBack(kSolarizedDark);

    date_format_list_.emplaceBack(datetime_format::kDateTime);
    date_format_list_.emplaceBack(datetime_format::kDashedDate);
}

void Preferences::on_pBtnApply_clicked() { emit SUpdateConfig(app_, shared_, section_); }

void Preferences::on_pBtnDocumentDir_clicked()
{
    const QString base_path { QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) };
    const QString current_relative { ui->pBtnDocumentDir->text() };
    const QString current_absolute { QDir(base_path).filePath(current_relative) };

    QDir().mkpath(current_absolute);

    const QString selected_path { QFileDialog::getExistingDirectory(this, tr("Select Directory"), current_absolute) };
    if (!selected_path.isEmpty()) {
        const QString relative_path { (selected_path == base_path) ? QString() : QDir(base_path).relativeFilePath(selected_path) };
        shared_.document_dir = relative_path;
        ui->pBtnDocumentDir->setText(relative_path);
    }
}

void Preferences::on_pBtnResetDocumentDir_clicked()
{
    shared_.document_dir = QString();
    ui->pBtnDocumentDir->setText(QString());
}

void Preferences::ResizeLine(QLineEdit* line, CString& text) { line->setMinimumWidth(QFontMetrics(line->font()).horizontalAdvance(text) + 8); }

void Preferences::InitText(Section section)
{
    if (section == Section::kFinance) {
        ui->labelRateDecimal->setText(tr("FXRate Decimal"));
        ui->labelDefaultUnit->setText(tr("Base Currency"));
    }
}

void Preferences::on_comboDefaultUnit_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    shared_.default_unit = ui->comboDefaultUnit->currentData().toInt();
}

void Preferences::on_spinAmountDecimal_editingFinished() { section_.amount_decimal = ui->spinAmountDecimal->value(); }

void Preferences::on_spinRateDecimal_editingFinished() { section_.rate_decimal = ui->spinRateDecimal->value(); }

void Preferences::on_comboTheme_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    app_.theme = ui->comboTheme->currentText();
}

void Preferences::on_comboLanguage_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    app_.language = ui->comboLanguage->currentText();
}

void Preferences::on_comboDateFormat_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    section_.date_format = ui->comboDateFormat->currentText();
}

void Preferences::on_comboSeparator_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    app_.separator = ui->comboSeparator->currentText();
}

void Preferences::on_lineCompany_editingFinished()
{
    app_.company = ui->lineCompany->text();
    ResizeLine(ui->lineCompany, app_.company);
}

void Preferences::on_comboPrinter_currentIndexChanged(int index)
{
    Q_UNUSED(index)
    app_.printer = ui->comboPrinter->currentText();
}

void Preferences::on_spinQuantityDecimal_editingFinished() { section_.quantity_decimal = ui->spinQuantityDecimal->value(); }

void Preferences::on_chkBoxDeleteConfirm_checkStateChanged(const Qt::CheckState& arg1) { app_.delete_confirm = (arg1 == Qt::Checked); }

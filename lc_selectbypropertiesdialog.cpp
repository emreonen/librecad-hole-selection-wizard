#include "lc_selectbypropertiesdialog.h"
#include <QColorDialog>

LC_SelectByPropertiesDialog::LC_SelectByPropertiesDialog(QWidget *parent,
                                                         const QStringList &layers,
                                                         const QString &activeLayer,
                                                         const QStringList &lineTypes,
                                                         const SavedState *s)
    : QDialog(parent)
{
    setWindowTitle(tr("Hole Selection Wizard"));
    setMinimumWidth(400);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setSpacing(8);

    QLabel *info = new QLabel(tr("Select circles and arcs by properties.\nUncheck filters you don't need."));
    info->setStyleSheet("color:#666; font-size:11px;");
    info->setWordWrap(true);
    main->addWidget(info);

    // ── Color ────────────────────────────────────────────────
    QGroupBox *grpColor = new QGroupBox(tr("Color Filter"));
    QVBoxLayout *colorLay = new QVBoxLayout(grpColor);
    QHBoxLayout *colorRow = new QHBoxLayout();
    chkColor = new QCheckBox(tr("Filter by color:"));
    chkColor->setChecked(s ? s->filterColor : true);
    cmbColor = new QComboBox();
    cmbColor->addItem(tr("ByLayer"));
    cmbColor->addItem(tr("Custom..."));
    cmbColor->setCurrentIndex(s ? s->colorComboIdx : 0);
    cmbColor->setEnabled(chkColor->isChecked());
    if (s) pickedColor = s->color;
    btnPickColor = new QPushButton(tr("Pick Color"));
    btnPickColor->setFixedWidth(90);
    lblColorPreview = new QLabel();
    lblColorPreview->setFixedSize(32, 22);
    lblColorPreview->setFrameStyle(QFrame::Box | QFrame::Plain);
    colorRow->addWidget(chkColor);
    colorRow->addWidget(cmbColor);
    colorRow->addWidget(btnPickColor);
    colorRow->addWidget(lblColorPreview);
    colorRow->addStretch();
    colorLay->addLayout(colorRow);
    main->addWidget(grpColor);

    // ── Line Type ────────────────────────────────────────────
    QGroupBox *grpLT = new QGroupBox(tr("Line Type Filter"));
    QHBoxLayout *ltRow = new QHBoxLayout(grpLT);
    chkLineType = new QCheckBox(tr("Filter by line type:"));
    chkLineType->setChecked(s ? s->filterLType : true);
    cmbLineType = new QComboBox();
    cmbLineType->addItem(tr("ByLayer"));
    if (!lineTypes.isEmpty()) {
        for (const QString &lt : lineTypes)
            if (lt != "ByLayer") cmbLineType->addItem(lt);
    } else {
        cmbLineType->addItems({"Continuous","Dash","Dot","DashDot","DashDotDot","Center"});
    }
    cmbLineType->setCurrentIndex(s ? s->lineTypeIdx : 0);
    cmbLineType->setEnabled(chkLineType->isChecked());
    ltRow->addWidget(chkLineType);
    ltRow->addWidget(cmbLineType);
    ltRow->addStretch();
    main->addWidget(grpLT);

    // ── Radius ───────────────────────────────────────────────
    QGroupBox *grpRad = new QGroupBox(tr("Diameter Filter (Circles + Arcs)"));
    QVBoxLayout *radLay = new QVBoxLayout(grpRad);
    QHBoxLayout *r1 = new QHBoxLayout();
    chkRadius = new QCheckBox(tr("Diameter (Ø):"));
    chkRadius->setFixedWidth(110);
    chkRadius->setChecked(s ? s->filterRadius : true);
    spinRadius = new QDoubleSpinBox();
    spinRadius->setRange(0.001, 99999);
    spinRadius->setValue(s ? s->radius : 10.0);
    spinRadius->setSuffix(tr(" mm"));
    spinRadius->setDecimals(3);
    spinRadius->setEnabled(chkRadius->isChecked());
    r1->addWidget(chkRadius);
    r1->addWidget(spinRadius);
    radLay->addLayout(r1);
    QHBoxLayout *tl = new QHBoxLayout();
    QLabel *lblTol = new QLabel(tr("Tolerance (±):"));
    lblTol->setFixedWidth(110);
    spinTolerance = new QDoubleSpinBox();
    spinTolerance->setRange(0.0001, 10);
    spinTolerance->setValue(s ? s->tolerance : 0.01);
    spinTolerance->setSuffix(tr(" mm"));
    spinTolerance->setDecimals(4);
    tl->addWidget(lblTol);
    tl->addWidget(spinTolerance);
    radLay->addLayout(tl);
    main->addWidget(grpRad);

    // ── Layer ────────────────────────────────────────────────
    QGroupBox *grpLay = new QGroupBox(tr("Layer Filter"));
    QVBoxLayout *layLay = new QVBoxLayout(grpLay);
    QHBoxLayout *layRow = new QHBoxLayout();
    chkLayer = new QCheckBox(tr("Filter by layer:"));
    chkLayer->setChecked(s ? s->filterLayer : true);
    cmbLayer = new QComboBox();
    if (!layers.isEmpty()) {
        cmbLayer->addItems(layers);
        int idx = s ? s->layerIdx : layers.indexOf(activeLayer);
        if (idx >= 0) cmbLayer->setCurrentIndex(idx);
    }
    cmbLayer->setEnabled(chkLayer->isChecked());
    layRow->addWidget(chkLayer);
    layRow->addWidget(cmbLayer);
    layLay->addLayout(layRow);
    lblAutoLayer = new QLabel(tr("✦ Active layer: \"%1\"")
                              .arg(activeLayer.isEmpty() ? "0" : activeLayer));
    lblAutoLayer->setStyleSheet("color:#2a7; font-size:11px;");
    lblAutoLayer->setWordWrap(true);
    layLay->addWidget(lblAutoLayer);
    main->addWidget(grpLay);

    // ── Apply To ─────────────────────────────────────────────
    QGroupBox *grpArea = new QGroupBox(tr("Apply To"));
    QVBoxLayout *areaLay = new QVBoxLayout(grpArea);
    rdoEntireLayer = new QRadioButton(tr("Entire active layer"));
    rdoUserDefined = new QRadioButton(tr("User defined area"));

    // Önceki alan seçimini geri yükle
    if (s && s->area == UserDefined) {
        rdoUserDefined->setChecked(true);
    } else {
        rdoEntireLayer->setChecked(true);
    }

    QHBoxLayout *areaRow = new QHBoxLayout();
    btnDefineArea = new QPushButton(tr("Define Area..."));
    btnDefineArea->setEnabled(rdoUserDefined->isChecked());
    lblAreaStatus = new QLabel(s && s->area == UserDefined ? tr("Area defined") : tr("No area defined"));
    lblAreaStatus->setStyleSheet("color:#999; font-size:11px;");
    areaRow->addWidget(btnDefineArea);
    areaRow->addWidget(lblAreaStatus);
    areaRow->addStretch();
    areaLay->addWidget(rdoEntireLayer);
    areaLay->addWidget(rdoUserDefined);
    areaLay->addLayout(areaRow);
    main->addWidget(grpArea);

    // ── Buttons ──────────────────────────────────────────────
    QHBoxLayout *btnLay = new QHBoxLayout();
    btnOk     = new QPushButton(tr("✔ Select"));
    btnCancel = new QPushButton(tr("Cancel"));
    btnOk->setDefault(true);
    btnOk->setFixedWidth(90);
    btnCancel->setFixedWidth(90);
    btnLay->addStretch();
    btnLay->addWidget(btnOk);
    btnLay->addWidget(btnCancel);
    main->addLayout(btnLay);

    connect(chkColor,    &QCheckBox::toggled, this, &LC_SelectByPropertiesDialog::onChkColorToggled);
    connect(chkRadius,   &QCheckBox::toggled, this, &LC_SelectByPropertiesDialog::onChkRadiusToggled);
    connect(chkLayer,    &QCheckBox::toggled, this, &LC_SelectByPropertiesDialog::onChkLayerToggled);
    connect(chkLineType, &QCheckBox::toggled, this, &LC_SelectByPropertiesDialog::onChkLineTypeToggled);
    connect(cmbColor, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LC_SelectByPropertiesDialog::onColorComboChanged);
    connect(btnPickColor,  &QPushButton::clicked, this, &LC_SelectByPropertiesDialog::onPickColor);
    connect(btnDefineArea, &QPushButton::clicked, this, &LC_SelectByPropertiesDialog::onDefineAreaClicked);
    connect(rdoUserDefined, &QRadioButton::toggled, btnDefineArea, &QPushButton::setEnabled);
    connect(btnOk,     &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    updateColorPreview();
    updateColorUI();
}

LC_SelectByPropertiesDialog::SavedState LC_SelectByPropertiesDialog::getSavedState() const {
    SavedState s;
    s.filterColor  = chkColor->isChecked();
    s.filterRadius = chkRadius->isChecked();
    s.filterLayer  = chkLayer->isChecked();
    s.filterLType  = chkLineType->isChecked();
    s.colorByLayer = (cmbColor->currentIndex() == 0);
    s.color        = pickedColor;
    s.radius       = spinRadius->value();
    s.tolerance    = spinTolerance->value();
    s.colorComboIdx= cmbColor->currentIndex();
    s.lineTypeIdx  = cmbLineType->currentIndex();
    s.layerIdx     = cmbLayer->currentIndex();
    s.area         = rdoEntireLayer->isChecked() ? EntireLayer : UserDefined;
    return s;
}

void LC_SelectByPropertiesDialog::onPickColor() {
    QColor c = QColorDialog::getColor(pickedColor, this, tr("Pick Color"));
    if (c.isValid()) { pickedColor = c; updateColorPreview(); }
}

void LC_SelectByPropertiesDialog::updateColorPreview() {
    lblColorPreview->setStyleSheet(
        QString("background-color:%1; border:1px solid #666;").arg(pickedColor.name()));
}

void LC_SelectByPropertiesDialog::onChkColorToggled(bool checked) {
    cmbColor->setEnabled(checked);
    updateColorUI();
}

void LC_SelectByPropertiesDialog::onColorComboChanged(int) {
    updateColorUI();
}

void LC_SelectByPropertiesDialog::updateColorUI() {
    bool checked = chkColor->isChecked();
    bool custom  = (cmbColor->currentIndex() == 1);
    btnPickColor->setEnabled(checked && custom);
    lblColorPreview->setVisible(checked && custom);
}

void LC_SelectByPropertiesDialog::onChkRadiusToggled(bool checked) {
    spinRadius->setEnabled(checked);
}

void LC_SelectByPropertiesDialog::onChkLayerToggled(bool checked) {
    cmbLayer->setEnabled(checked);
}

void LC_SelectByPropertiesDialog::onChkLineTypeToggled(bool checked) {
    cmbLineType->setEnabled(checked);
}

void LC_SelectByPropertiesDialog::onDefineAreaClicked() {
    emit defineAreaRequested();
    accept();
}

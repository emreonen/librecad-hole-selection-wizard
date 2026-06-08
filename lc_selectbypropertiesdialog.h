#ifndef LC_SELECTBYPROPERTIESDIALOG_H
#define LC_SELECTBYPROPERTIESDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QRadioButton>
#include <QColor>
#include <QStringList>
#include <QFrame>

class LC_SelectByPropertiesDialog : public QDialog {
    Q_OBJECT
public:
    enum SearchArea { EntireLayer, UserDefined };

    // Önceki değerleri saklamak için struct
    struct SavedState {
        bool filterColor  = true;
        bool filterRadius = true;
        bool filterLayer  = true;
        bool filterLType  = true;
        bool colorByLayer = true;
        QColor color{Qt::red};
        double radius     = 10.0;
        double tolerance  = 0.01;
        int colorComboIdx = 0;
        int lineTypeIdx   = 0;
        int layerIdx      = 0;
        SearchArea area   = EntireLayer;
    };

    explicit LC_SelectByPropertiesDialog(QWidget *parent = nullptr,
                                         const QStringList &layers = QStringList(),
                                         const QString &activeLayer = QString(),
                                         const QStringList &lineTypes = QStringList(),
                                         const SavedState *savedState = nullptr);

    bool useColor()    const { return chkColor->isChecked(); }
    bool useRadius()   const { return chkRadius->isChecked(); }
    bool useLayer()    const { return chkLayer->isChecked(); }
    bool useLineType() const { return chkLineType->isChecked(); }

    QColor  selectedColor()    const { return pickedColor; }
    bool    colorIsByLayer()   const { return cmbColor->currentIndex() == 0; }
    double  radius()           const { return spinRadius->value() / 2.0; }
    double  tolerance()        const { return spinTolerance->value(); }
    QString selectedLayer()    const { return cmbLayer->currentText(); }
    QString selectedLineType() const { return cmbLineType->currentText(); }
    SearchArea searchArea()    const { return rdoEntireLayer->isChecked() ? EntireLayer : UserDefined; }

    // Mevcut durumu kaydet
    SavedState getSavedState() const;

signals:
    void defineAreaRequested();

private slots:
    void onPickColor();
    void onChkColorToggled(bool checked);
    void onChkRadiusToggled(bool checked);
    void onChkLayerToggled(bool checked);
    void onChkLineTypeToggled(bool checked);
    void onColorComboChanged(int index);
    void onDefineAreaClicked();

private:
    QCheckBox   *chkColor;
    QComboBox   *cmbColor;
    QPushButton *btnPickColor;
    QLabel      *lblColorPreview;
    QColor       pickedColor{Qt::red};

    QCheckBox      *chkRadius;
    QDoubleSpinBox *spinRadius;
    QDoubleSpinBox *spinTolerance;

    QCheckBox *chkLineType;
    QComboBox *cmbLineType;

    QCheckBox *chkLayer;
    QComboBox *cmbLayer;
    QLabel    *lblAutoLayer;

    QRadioButton *rdoEntireLayer;
    QRadioButton *rdoUserDefined;
    QPushButton  *btnDefineArea;
    QLabel       *lblAreaStatus;

    QPushButton *btnOk;
    QPushButton *btnCancel;

    void updateColorPreview();
    void updateColorUI();
};

#endif

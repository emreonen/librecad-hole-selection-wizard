#ifndef LC_ACTIONSELECTBYPROPERTIES_H
#define LC_ACTIONSELECTBYPROPERTIES_H

#include "rs_previewactioninterface.h"
#include "rs_vector.h"
#include <QColor>
#include "lc_selectbypropertiesdialog.h"

class LC_ActionSelectByProperties : public RS_PreviewActionInterface {
    Q_OBJECT
public:
    LC_ActionSelectByProperties(LC_ActionContext *actionContext);
    void init(int status) override;
    void trigger() override;

protected:
    void doInitialInit() override;
    void onMouseLeftButtonRelease(int status, LC_MouseEvent *e) override;
    void onMouseRightButtonRelease(int status, LC_MouseEvent *e) override;
    void onMouseMoveEvent(int status, LC_MouseEvent *e) override;
    void updateMouseButtonHints() override;

private:
    void collectLayerInfo();
    void openDialog(bool isReopen = false);
    void storeDialogValues(LC_SelectByPropertiesDialog &dlg);
    void showDialogAndFilter();
    void applyFilters(bool useArea, RS_Vector corner1, RS_Vector corner2);
    void applyFiltersToSelected(double x1, double y1, double x2, double y2);
    bool isLayerVisible(RS_Entity *e) const;

    // Filtre değerleri
    bool m_filterColor  = false;
    bool m_filterRadius = false;
    bool m_filterLayer  = false;
    bool m_filterLType  = false;
    bool m_colorByLayer = true;
    QColor m_color;
    double m_radius     = 4.0;
    double m_tolerance  = 0.01;
    QString m_layer;
    QString m_lineType;
    int m_searchArea    = 0;

    // Alan seçimi
    bool m_waitingForArea = false;
    bool m_areaSelected   = false;
    RS_Vector m_corner1{false};
    RS_Vector m_corner2{false};

    // Dialog için listeler
    QString m_activeLayer;
    QStringList m_layerList;
    QStringList m_lineTypeList;

    // Dialog durumunu sakla
    bool m_hasSavedState = false;
    LC_SelectByPropertiesDialog::SavedState m_savedState;

    enum Status { Normal = 0, SelectCorner1, SelectCorner2 };
};

#endif

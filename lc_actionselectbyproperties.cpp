#include "lc_actionselectbyproperties.h"
#include "lc_selectbypropertiesdialog.h"
#include "rs_selection.h"
#include "rs_entity.h"
#include "rs_entitycontainer.h"
#include "rs_graphic.h"
#include "rs_layer.h"
#include "rs_pen.h"
#include <cmath>

LC_ActionSelectByProperties::LC_ActionSelectByProperties(LC_ActionContext *actionContext)
    : RS_PreviewActionInterface("Hole Selection Wizard", actionContext, RS2::ActionSelectAll)
{
    m_actionType = RS2::ActionSelectAll;
}

void LC_ActionSelectByProperties::init(int status) {
    RS_PreviewActionInterface::init(status);
}

void LC_ActionSelectByProperties::doInitialInit() {
    collectLayerInfo();
    openDialog();
}

void LC_ActionSelectByProperties::trigger() {}

void LC_ActionSelectByProperties::collectLayerInfo() {
    m_activeLayer = "";
    m_layerList.clear();
    m_lineTypeList.clear();
    m_lineTypeList << "ByLayer" << "Continuous" << "Dash" << "Dot"
                   << "DashDot" << "DashDotDot" << "Center";

    if (m_graphic) {
        RS_LayerList *ll = m_graphic->getLayerList();
        if (ll) {
            for (int i = 0; i < ll->count(); i++) {
                RS_Layer *l = ll->at(i);
                if (l) m_layerList << l->getName();
            }
            RS_Layer *al = ll->getActive();
            if (al) m_activeLayer = al->getName();
        }
    }
}

bool LC_ActionSelectByProperties::isLayerVisible(RS_Entity *e) const {
    if (!e) return false;
    RS_Layer *layer = e->getLayer();
    if (!layer) return false;
    return !layer->isFrozen();
}

void LC_ActionSelectByProperties::openDialog() {
    const LC_SelectByPropertiesDialog::SavedState *statePtr =
        m_hasSavedState ? &m_savedState : nullptr;

    LC_SelectByPropertiesDialog dlg(nullptr, m_layerList, m_activeLayer,
                                     m_lineTypeList, statePtr);

    connect(&dlg, &LC_SelectByPropertiesDialog::defineAreaRequested, [this, &dlg](){
        m_savedState = dlg.getSavedState();
        m_savedState.area = LC_SelectByPropertiesDialog::UserDefined;
        m_hasSavedState = true;
        m_waitingForArea = true;
        m_areaSelected = false;
        setStatus(SelectCorner1);
    });

    if (dlg.exec() != QDialog::Accepted) {
        if (!m_waitingForArea) finish(false);
        return;
    }

    m_savedState = dlg.getSavedState();
    m_hasSavedState = true;
    storeDialogValues(dlg);

    if (m_searchArea == 1) {
        m_waitingForArea = true;
        m_areaSelected = false;
        setStatus(SelectCorner1);
    } else {
        applyFilters(false, RS_Vector(false), RS_Vector(false));
        finish(false);
    }
}

void LC_ActionSelectByProperties::storeDialogValues(LC_SelectByPropertiesDialog &dlg) {
    m_filterColor  = dlg.useColor();
    m_filterRadius = dlg.useRadius();
    m_filterLayer  = dlg.useLayer();
    m_filterLType  = dlg.useLineType();
    m_colorByLayer = dlg.colorIsByLayer();
    m_color        = dlg.selectedColor();
    m_radius       = dlg.radius();
    m_tolerance    = dlg.tolerance();
    m_layer        = dlg.useLayer() ? dlg.selectedLayer() : m_activeLayer;
    m_lineType     = dlg.selectedLineType();
    m_searchArea   = (int)dlg.searchArea();
}

void LC_ActionSelectByProperties::showDialogAndFilter() {
    RS_Selection sel(*m_container, m_viewport);
    sel.selectAll(false);

    double x1 = std::min(m_corner1.x, m_corner2.x);
    double y1 = std::min(m_corner1.y, m_corner2.y);
    double x2 = std::max(m_corner1.x, m_corner2.x);
    double y2 = std::max(m_corner1.y, m_corner2.y);

    // Alan içindeki görünür katmanlardaki daire/yayları seç
    for (auto it = m_container->begin(); it != m_container->end(); ++it) {
        RS_Entity *e = *it;
        if (!e) continue;
        if (!isLayerVisible(e)) continue;
        RS2::EntityType et = e->rtti();
        if (et != RS2::EntityCircle && et != RS2::EntityArc) continue;
        RS_Vector center = e->getCenter();
        if (center.x >= x1 && center.x <= x2 &&
            center.y >= y1 && center.y <= y2) {
            sel.selectSingle(e);
        }
    }
    updateSelectionWidget();

    // Kaydedilmiş durumla diyalogu aç
    const LC_SelectByPropertiesDialog::SavedState *statePtr =
        m_hasSavedState ? &m_savedState : nullptr;

    LC_SelectByPropertiesDialog dlg(nullptr, m_layerList, m_activeLayer,
                                     m_lineTypeList, statePtr);

    connect(&dlg, &LC_SelectByPropertiesDialog::defineAreaRequested, [this, &dlg](){
        // Mevcut durumu kaydet ve yeni alan seçimine geç
        m_savedState = dlg.getSavedState();
        m_savedState.area = LC_SelectByPropertiesDialog::UserDefined;
        m_hasSavedState = true;
        m_areaSelected = false;
        m_waitingForArea = true;
        // Seçimi temizle
        RS_Selection sel2(*m_container, m_viewport);
        sel2.selectAll(false);
        updateSelectionWidget();
        setStatus(SelectCorner1);
    });

    int result = dlg.exec();

    // Yeni alan seçimi istendi (Define Area tıklandı)
    if (m_waitingForArea) {
        // showDialogAndFilter'dan çıkıyoruz, 
        // onMouseLeftButtonRelease yeni alanı alacak
        return;
    }

    if (result != QDialog::Accepted) {
        // İptal: seçimi temizle ve bitir
        sel.selectAll(false);
        updateSelectionWidget();
        finish(false);
        return;
    }

    m_savedState = dlg.getSavedState();
    m_hasSavedState = true;
    storeDialogValues(dlg);
    applyFiltersToSelected(x1, y1, x2, y2);
    finish(false);
}

void LC_ActionSelectByProperties::applyFiltersToSelected(double x1, double y1, double x2, double y2) {
    for (auto it = m_container->begin(); it != m_container->end(); ++it) {
        RS_Entity *e = *it;
        if (!e || !e->isSelected()) continue;

        bool keep = true;

        if (!isLayerVisible(e)) { e->setSelected(false); continue; }

        if (m_filterLayer && !m_layer.isEmpty()) {
            RS_Layer *el = e->getLayer();
            if (!el || el->getName() != m_layer) keep = false;
        }
        if (keep && m_filterColor) {
            if (m_colorByLayer) {
                if (e->getPen(false).getColor() != RS_Color(RS2::FlagByLayer)) keep = false;
            } else {
                RS_Color ec = e->getPen(true).getColor();
                if (abs(ec.red()-m_color.red())>10 ||
                    abs(ec.green()-m_color.green())>10 ||
                    abs(ec.blue()-m_color.blue())>10) keep = false;
            }
        }
        if (keep && m_filterLType) {
            RS_Pen pen = e->getPen(false);
            if (m_lineType == "ByLayer") {
                if (pen.getLineType() != RS2::LineByLayer) keep = false;
            } else {
                RS2::LineType lt = pen.getLineType();
                bool ok = false;
                if      (m_lineType=="Continuous" && lt==RS2::SolidLine)   ok=true;
                else if (m_lineType=="Dash"       && lt==RS2::DashLine)    ok=true;
                else if (m_lineType=="Dot"        && lt==RS2::DotLine)     ok=true;
                else if (m_lineType=="DashDot"    && lt==RS2::DashDotLine) ok=true;
                else if (m_lineType=="DashDotDot" && lt==RS2::DivideLine)  ok=true;
                else if (m_lineType=="Center"     && lt==RS2::CenterLine)  ok=true;
                if (!ok) keep = false;
            }
        }
        if (keep && m_filterRadius) {
            if (fabs(e->getRadius() - m_radius) > m_tolerance) keep = false;
        }
        if (!keep) e->setSelected(false);
    }
    updateSelectionWidget();
}

void LC_ActionSelectByProperties::applyFilters(bool useArea, RS_Vector c1, RS_Vector c2) {
    RS_Selection sel(*m_container, m_viewport);
    sel.selectAll(false);

    double x1=0,y1=0,x2=0,y2=0;
    if (useArea) {
        x1=std::min(c1.x,c2.x); y1=std::min(c1.y,c2.y);
        x2=std::max(c1.x,c2.x); y2=std::max(c1.y,c2.y);
    }

    for (auto it = m_container->begin(); it != m_container->end(); ++it) {
        RS_Entity *e = *it;
        if (!e) continue;
        if (!isLayerVisible(e)) continue;
        RS2::EntityType et = e->rtti();
        if (et != RS2::EntityCircle && et != RS2::EntityArc) continue;

        if (useArea) {
            RS_Vector center = e->getCenter();
            if (center.x<x1||center.x>x2||center.y<y1||center.y>y2) continue;
        }
        if (m_filterLayer && !m_layer.isEmpty()) {
            RS_Layer *el = e->getLayer();
            if (!el || el->getName() != m_layer) continue;
        }
        if (m_filterColor) {
            if (m_colorByLayer) {
                if (e->getPen(false).getColor() != RS_Color(RS2::FlagByLayer)) continue;
            } else {
                RS_Color ec = e->getPen(true).getColor();
                if (abs(ec.red()-m_color.red())>10 ||
                    abs(ec.green()-m_color.green())>10 ||
                    abs(ec.blue()-m_color.blue())>10) continue;
            }
        }
        if (m_filterLType) {
            RS_Pen pen = e->getPen(false);
            if (m_lineType == "ByLayer") {
                if (pen.getLineType() != RS2::LineByLayer) continue;
            } else {
                RS2::LineType lt = pen.getLineType();
                bool ok = false;
                if      (m_lineType=="Continuous" && lt==RS2::SolidLine)   ok=true;
                else if (m_lineType=="Dash"       && lt==RS2::DashLine)    ok=true;
                else if (m_lineType=="Dot"        && lt==RS2::DotLine)     ok=true;
                else if (m_lineType=="DashDot"    && lt==RS2::DashDotLine) ok=true;
                else if (m_lineType=="DashDotDot" && lt==RS2::DivideLine)  ok=true;
                else if (m_lineType=="Center"     && lt==RS2::CenterLine)  ok=true;
                if (!ok) continue;
            }
        }
        if (m_filterRadius) {
            if (fabs(e->getRadius() - m_radius) > m_tolerance) continue;
        }
        sel.selectSingle(e);
    }
    updateSelectionWidget();
}

void LC_ActionSelectByProperties::onMouseLeftButtonRelease(int status, LC_MouseEvent *e) {
    if (!m_waitingForArea) return;
    RS_Vector pos = e->snapPoint;
    if (status == SelectCorner1) {
        m_corner1 = pos;
        setStatus(SelectCorner2);
    } else if (status == SelectCorner2) {
        m_corner2 = pos;
        m_waitingForArea = false;
        m_areaSelected = true;
        showDialogAndFilter();
    }
}

void LC_ActionSelectByProperties::onMouseRightButtonRelease(int status, LC_MouseEvent *e) {
    m_waitingForArea = false;
    m_areaSelected = false;
    finish(false);
}

void LC_ActionSelectByProperties::onMouseMoveEvent(int status, LC_MouseEvent *e) {
    deletePreview();
    if (status == SelectCorner2 && m_corner1.valid) {
        RS_Vector pos = e->snapPoint;
        previewLine(m_corner1, RS_Vector(pos.x, m_corner1.y));
        previewLine(RS_Vector(pos.x, m_corner1.y), pos);
        previewLine(pos, RS_Vector(m_corner1.x, pos.y));
        previewLine(RS_Vector(m_corner1.x, pos.y), m_corner1);
        drawPreview();
    }
}

void LC_ActionSelectByProperties::updateMouseButtonHints() {
    if (getStatus() == SelectCorner1)
        updateMouseWidgetTRCancel(tr("Click first corner of selection area"));
    else if (getStatus() == SelectCorner2)
        updateMouseWidgetTRCancel(tr("Click second corner of selection area"));
}

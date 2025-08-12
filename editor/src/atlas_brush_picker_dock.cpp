#include "atlas_brush_picker_dock.h"
#include "scene/atlas_brush_picker.h"

SQAtlasBrushPickerDock::SQAtlasBrushPickerDock(SQFileSystemModel *model, QWidget *parent)
	: QDockWidget("Atlas Brush Picker", parent), m_Editor(new SQAtlasBrushPicker(model, this)) {
	setWidget(m_Editor);
	setObjectName("AtlasBrushPicker");
}

SQAtlasBrushPickerDock::~SQAtlasBrushPickerDock() {}

void SQAtlasBrushPickerDock::on_layer_selection_about_to_change() { m_Editor->setDisabled(true); }

void SQAtlasBrushPickerDock::on_tilemap_layer_selection_changed(QString atlas_full_path, int layer_index) {
	m_Editor->setDisabled(false);
	m_Editor->on_current_atlas_changed(atlas_full_path, layer_index);
}

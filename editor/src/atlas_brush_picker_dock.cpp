#include "atlas_brush_picker_dock.h"
#include "scene/atlas_brush_picker.h"

SQAtlasBrushPickerDock::SQAtlasBrushPickerDock(SQFileSystemModel *model, QWidget *parent)
	: QDockWidget("Atlas Brush Picker", parent), m_Editor(new SQAtlasBrushPicker(model, this)) {
	setWidget(m_Editor);
	setObjectName("AtlasBrushPicker");
}

SQAtlasBrushPickerDock::~SQAtlasBrushPickerDock() {}

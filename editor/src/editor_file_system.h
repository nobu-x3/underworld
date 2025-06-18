#pragma once

#include <QString>

QString get_project_full_path();

QString get_base_path_from_abs(const QString& absolute_path);

QString get_abs_path_from_base(const QString& base_path);

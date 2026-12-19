/*
    prefs.h

    Copyright (C) 2026 Adam Schumacher

    These contributions to neo are free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License as
    published by the Free Software Foundation, either version 3 of the
    License, or (at your option) any later version.

    neo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with neo. If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#ifndef PREFSFILE_H
#define PREFSFILE_H

#include <filesystem>

#include <optional>

#include "options.h"

/**************************************
 *             Functions              *
 *************************************/

std::filesystem::path get_prefs_path();
Neo::ArgMap ParsePrefsFile(std::optional<std::filesystem::path> configPath = std::nullopt);
std::optional<std::filesystem::path> expand_home(const std::string &path);

#endif // PREFSFILE_H
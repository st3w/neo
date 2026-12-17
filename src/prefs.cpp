/*
    prefs.cpp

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

#include "prefs.h"


#include <cstdlib>
#include <filesystem>

namespace fs = std::filesystem;

fs::path get_prefs_path() {
    if (const char* xdg_config = std::getenv("XDG_CONFIG_HOME")) {
        if (*xdg_config != '\0') {
            return fs::path(xdg_config) / "neo" / "prefs";
        }
    }
    return fs::path(getenv("HOME")) / ".config" / "neo" / "prefs";
}

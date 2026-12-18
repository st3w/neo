/*
    prefsfile.cpp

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

#include "prefsfile.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>
#include "options.h"
#include "cloud.h"

namespace fs = std::filesystem;

fs::path get_prefs_path() {
    return fs::path(getenv("HOME")) / ".neo";
}

constexpr std::string_view trim(std::string_view str) noexcept {
    constexpr std::string_view whitespace = " \t\n\r\f\v";
    const auto start = str.find_first_not_of(whitespace);
    if (start == std::string_view::npos) return {};

    const auto end = str.find_last_not_of(whitespace);
    return str.substr(start, end - start + 1);
}

std::unordered_map<int, std::string> ParsePrefsFile() {
    std::unordered_map<int, std::string> prefs;
    const fs::path path = get_prefs_path();
    int opt;

    if (!fs::exists(path)) return {};

    std::ifstream file(path);
    if (!file.is_open()) return {};

    std::string line;
    while (std::getline(file, line)) {
        const std::string_view line_view = trim(line);
        std::string_view key;
        std::string_view value;
        if (line_view.empty() || line_view[0] == '#') continue;

        // Parse key=value pairs here
        const auto pos = line_view.find('=');
        if (pos == std::string::npos) {
            key = trim(line_view);
        } else {
            key = trim(line_view.substr(0, pos));
            value = trim(line_view.substr(pos + 1));
        }

        for (option opt : long_options) {
            if (!opt.name) break;
            if (key == opt.name) {
                // if (early) {
                //     if (opt.val != LongOpts::COLORMODE) {
                //         break;
                //     }
                // } else {
                //     if (opt.val == LongOpts::COLORMODE) {
                //         break;
                //     }
                // }
                static_cast<void>(prefs.insert_or_assign(opt.val, std::string(value)));
                break;
            }
        } 
    }
    return prefs;
}
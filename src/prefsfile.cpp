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

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <pwd.h>
#include <string>
#include <string_view>
#include <unistd.h>
#include <vector>

#include "cloud.h"
#include "options.h"

namespace fs = std::filesystem;

// Default preferences file path (~/.neo)
fs::path get_prefs_path() { return fs::path(getenv("HOME")) / ".neo"; }


// Trim leading and trailing whitespace from a string view
constexpr std::string_view trim(std::string_view str) noexcept {
    constexpr std::string_view whitespace = " \t\n\r\f\v";
    const auto start = str.find_first_not_of(whitespace);
    if (start == std::string_view::npos)
        return {};

    const auto end = str.find_last_not_of(whitespace);
    return str.substr(start, end - start + 1);
}

// We can't always assume that the shell will expand ~ notation,
// so we handle it ourselves if the supplied path starts with ~
std::optional<fs::path> expand_home(const std::string &path) {
    if (path.empty())
        return std::nullopt;
    std::string expanded_path;

    if (path[0] == '~') {
        if (path.size() > 1 && path[1] == '/') {
            expanded_path = std::string(getenv("HOME")) + path.substr(1);
        } else {
            const auto slash_pos = path.find('/', 1);
            const std::string user = path.substr(1, slash_pos - 1);

            long bufsize = sysconf(_SC_GETPW_R_SIZE_MAX);
            if (bufsize == -1) {
                bufsize = 16384;
            }

            std::vector<char> buffer(bufsize);
            struct passwd pwd{};
            struct passwd *result = nullptr;
            int err = 0;

            while ((err = getpwnam_r(user.c_str(), &pwd, buffer.data(),
                                     buffer.size(), &result)) == ERANGE) {
                buffer.resize(buffer.size() * 2);
            }

            if (err != 0 || result == nullptr) {
                return std::nullopt;
            }

            expanded_path = std::string(pwd.pw_dir) + path.substr(slash_pos);
        }
    } else {
        expanded_path = path;
    }
    std::error_code ec;
    fs::path result_path = fs::canonical(expanded_path, ec);
    if (ec)
        return std::nullopt;
    return result_path;
}

// Parse the preferences file and return a map of options
Neo::ArgMap ParsePrefsFile(std::optional<std::filesystem::path> configPath) {
    Neo::ArgMap prefs;
    const fs::path path = configPath.value_or(get_prefs_path());

    if (!fs::exists(path))
        return {};

    std::ifstream file(path);
    if (!file.is_open())
        return {};

    std::string line;
    while (std::getline(file, line)) {
        const std::string_view line_view = trim(line);
        std::string_view key;
        std::string_view value;
        if (line_view.empty() || line_view[0] == '#')
            continue;

        const auto pos = line_view.find('=');
        if (pos == std::string::npos) {
            key = trim(line_view);
        } else {
            key = trim(line_view.substr(0, pos));
            value = trim(line_view.substr(pos + 1));
        }

        for (option opt : long_options) {
            if (!opt.name)
                break;
            if (key == opt.name) {

                static_cast<void>(
                    prefs.insert_or_assign(opt.val, std::string(value)));
                break;
            }
        }
    }
    return prefs;
}
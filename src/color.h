/*
    color.h

    Copyright (C) 2021 Stewart Reive
    Copyright (C) 2026 Adam Schumacher

    neo is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    neo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with neo. If not, see <http://www.gnu.org/licenses/>.
*/

// Long form options that have no short equivalent

#pragma once

#ifndef COLOR_H
#define COLOR_H

#include <vector>

using std::vector;

struct ColorContent {
    ColorContent() = default;
    explicit ColorContent(short col) : color(col) {}
    ColorContent(short col, short red, short green, short blue) :
        color(col), r(red), g(green), b(blue) {}

    short color = 0;
    short r = 0x7FFF;
    short g = 0x7FFF;
    short b = 0x7FFF;
};

vector<ColorContent> ParseColorFile(const char* filename);


#endif // COLOR_H


/*
    options.h

    Copyright (C) 2021 Stewart Reive, 2026 Adam Schumacher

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

#ifndef OPTIONS_H
#define OPTIONS_H

#include <getopt.h>
#include <climits>

#include <unordered_map>

#include "cloud.h"

namespace Neo {
    using ArgMap = std::unordered_map<int, std::string>;
}

/**************************************
 *               Enums                *
 *************************************/

enum LongOpts {
    CHARS = CHAR_MAX + 1,
    CHARSET,
    COLORMODE,
    MAXDPC,
    NOGLITCH,
    SHORTPCT,
    CONFIGFILE,
};

/**************************************
 *             Constants             *
 *************************************/

static constexpr option long_options[] = {
    {"async", no_argument, nullptr, 'a'},
    {"bold", required_argument, nullptr, 'b'},
    {"chars", required_argument, nullptr, LongOpts::CHARS},
    {"charset", required_argument, nullptr, LongOpts::CHARSET},
    {"color", required_argument, nullptr, 'c'},
    {"colorfile", required_argument, nullptr, 'C'},
    {"colormode", required_argument, nullptr, LongOpts::COLORMODE},
    {"configfile", required_argument, nullptr, LongOpts::CONFIGFILE},
    {"defaultbg", no_argument, nullptr, 'D'},
    {"density", required_argument, nullptr, 'd'},
    {"fps", required_argument, nullptr, 'f'},
    {"fullwidth", no_argument, nullptr, 'F'},
    {"glitchms", required_argument, nullptr, 'g'},
    {"glitchpct", required_argument, nullptr, 'G'},
    {"help", no_argument, nullptr, 'h'},
    {"lingerms", required_argument, nullptr, 'l'},
    {"maxdpc", required_argument, nullptr, LongOpts::MAXDPC},
    {"message", required_argument, nullptr, 'm'},
    {"noglitch", no_argument, nullptr, LongOpts::NOGLITCH},
    {"screensaver", no_argument, nullptr, 's'},
    {"shadingmode", required_argument, nullptr, 'M'},
    {"profile", no_argument, nullptr, 'p'},
    {"rippct", required_argument, nullptr, 'r'},
    {"shortpct", required_argument, nullptr, LongOpts::SHORTPCT},
    {"speed", required_argument, nullptr, 'S'},
    {"version", no_argument, nullptr, 'V'},
    {nullptr, no_argument, nullptr, 0}};

static constexpr char optstring[] = "A:ab:C:c:Dd:Ff:G:g:hl:M:m:pr:sS:V";

/**************************************
 *         External Variables         *
 *************************************/

extern bool screensaver;

/**************************************
 *             Functions              *
 *************************************/

void ParseArgsEarly(int argc, char *argv[], ColorMode *pUsrColorMode);
Neo::ArgMap ParseArgs(int argc, char *argv[]);
void ProcessArg(int opt, char *optarg, Cloud *pCloud, double *targetFPS,
                bool *profiling, char *appname);
void ProcessColorMode(char *optarg, ColorMode *pUsrColorMode);

#endif // OPTIONS_H
/*
    neo.cpp - The main program logic for neo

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

#include "neo.h"

#include <cstdio>
#include <cstring>
#include <getopt.h>
#include <locale.h>
#include <random>
#include <thread>
#include <utility>

#include "cleanup.h"
#include "cloud.h"
#include "droplet.h"
#include "options.h"
#include "prefsfile.h"
#include "help.h"

#ifdef __APPLE__
#define _XOPEN_SOURCE_EXTENDED 1
#endif

#ifdef HAVE_NCURSESW_H
#include <ncursesw/ncurses.h>
#else
#include <ncurses.h>
#endif

using namespace std;
using namespace chrono;

// Determine the correct ColorMode to use based on user input and
// the color capabilities that ncurses advertises.
ColorMode PickColorMode(ColorMode usrColorMode) {
    if (usrColorMode != ColorMode::INVALID)
        return usrColorMode;
    if (!has_colors())
        return ColorMode::MONO;
    if (COLORS >= 256) {
        if (can_change_color())
            return ColorMode::TRUECOLOR;
        else
            return ColorMode::COLOR256;
    }

    return ColorMode::COLOR16;
}

int InitCurses(ColorMode usrColorMode, ColorMode *pOutColorMode) {
    initscr();
    if (cbreak() != OK)
        Die("cbreak() failed\n");
    curs_set(0); // If this fails, the cursor may blink but it isn't fatal
    if (noecho() != OK)
        Die("noecho() failed\n");
    if (nodelay(stdscr, TRUE) != OK)
        Die("nodelay() failed\n");
    if (keypad(stdscr, true) != OK)
        Die("keypad() failed\n");

    if (usrColorMode != ColorMode::MONO && has_colors())
        start_color();
    *pOutColorMode = PickColorMode(usrColorMode);

    if (clear() != OK)
        Die("clear() failed\n");
    if (refresh() != OK)
        Die("refresh() failed\n");

    cursesInit = true;

    return 0;
}

void HandleInput(Cloud *pCloud) {
    int ch = getch();
    if (ch == -1)
        return;
    if (screensaver && ch != KEY_RESIZE) {
        Cleanup();
        exit(0);
    }
    switch (ch) {
    case KEY_RESIZE:
    case ' ':
        pCloud->Reset();
        pCloud->ForceDrawEverything();
        break;
    case 'a':
        pCloud->SetAsync(!pCloud->GetAsync());
        pCloud->SetColumnSpeeds();
        pCloud->UpdateDropletSpeeds();
        break;
    case 'p':
        pCloud->TogglePause();
        break;
    case KEY_UP: {
        float cps = pCloud->GetCharsPerSec();
        if (cps <= 0.5f)
            cps *= 2.0f;
        else
            cps += 1.0f;
        cps = min(cps, 1000.0f);
        pCloud->SetCharsPerSec(cps);
        break;
    }
    case KEY_DOWN: {
        float cps = pCloud->GetCharsPerSec();
        if (cps <= 1.0f)
            cps /= 2.0f;
        else
            cps -= 1.0f;
        pCloud->SetCharsPerSec(cps);
        break;
    }
    case KEY_LEFT: {
        if (pCloud->GetGlitchy()) {
            float gpct = pCloud->GetGlitchPct();
            gpct -= 0.05f;
            gpct = max(gpct, 0.0f);
            pCloud->SetGlitchPct(gpct);
        }
        break;
    }
    case KEY_RIGHT: {
        if (pCloud->GetGlitchy()) {
            float gpct = pCloud->GetGlitchPct();
            gpct += 0.05f;
            gpct = min(gpct, 1.0f);
            pCloud->SetGlitchPct(gpct);
        }
        break;
    }
    case '\t': {
        if (pCloud->GetShadingMode() == Cloud::ShadingMode::RANDOM)
            pCloud->SetShadingMode(Cloud::ShadingMode::DISTANCE_FROM_HEAD);
        else
            pCloud->SetShadingMode(Cloud::ShadingMode::RANDOM);
        break;
    }
    case 'q':
    case 27: // ESC
        pCloud->SetRaining(false);
        break;
    case '1':
        pCloud->SetColor(Color::GREEN);
        break;
    case '2':
        pCloud->SetColor(Color::GREEN2);
        break;
    case '3':
        pCloud->SetColor(Color::GREEN3);
        break;
    case '4':
        pCloud->SetColor(Color::GOLD);
        break;
    case '5':
        pCloud->SetColor(Color::PINK2);
        break;
    case '6':
        pCloud->SetColor(Color::RED);
        break;
    case '7':
        pCloud->SetColor(Color::BLUE);
        break;
    case '8':
        pCloud->SetColor(Color::CYAN);
        break;
    case '9':
        pCloud->SetColor(Color::PURPLE);
        break;
    case '0':
        pCloud->SetColor(Color::GRAY);
        break;
    case '!':
        pCloud->SetColor(Color::RAINBOW);
        break;
    case '@':
        pCloud->SetColor(Color::YELLOW);
        break;
    case '#':
        pCloud->SetColor(Color::ORANGE);
        break;
    case '$':
        pCloud->SetColor(Color::PINK);
        break;
    case '%':
        pCloud->SetColor(Color::VAPORWAVE);
        break;
    case '-': {
        float density = pCloud->GetDropletDensity();
        density -= 0.25f;
        density = max(density, 0.01f);
        pCloud->SetDropletDensity(density);
        break;
    }
    case '+': {
        float density = pCloud->GetDropletDensity();
        density += 0.25f;
        density = min(density, 5.0f);
        pCloud->SetDropletDensity(density);
        break;
    }
    default:
        break;
    }
}

// This is a rudimentary profiler that keeps track of how long this
// app takes and how long ncurses refresh() takes.
void Profiler(Cloud &cloud) {
    high_resolution_clock::time_point prevTime = high_resolution_clock::now();
    high_resolution_clock::time_point curTime;
    high_resolution_clock::time_point curTime2;
    nanoseconds elapsed;

    FILE *fp = fopen("time_profile.txt", "w+");

    while (cloud.Raining()) {
        HandleInput(&cloud);
        cloud.Rain();
        curTime2 = high_resolution_clock::now();
        elapsed = duration_cast<nanoseconds>(curTime2 - prevTime);
        fprintf(fp, "app_ns=%lld\n",
                static_cast<long long int>(elapsed.count()));
        refresh();

        curTime = high_resolution_clock::now();
        elapsed = duration_cast<nanoseconds>(curTime - curTime2);
        fprintf(fp, "refresh_ns=%lld\n",
                static_cast<long long int>(elapsed.count()));
        prevTime = curTime;
    }

    fclose(fp);
}

void MainLoop(Cloud &cloud, double targetFPS) {
    const nanoseconds targetPeriod(
        static_cast<uint64_t>(round(1.0 / targetFPS * 1.0e9)));
    high_resolution_clock::time_point prevTime = high_resolution_clock::now();
    high_resolution_clock::time_point curTime;
    nanoseconds elapsed;
    nanoseconds prevDelay(5);
    nanoseconds curDelay;
    nanoseconds calcDelay;

    while (cloud.Raining()) {
        HandleInput(&cloud);
        cloud.Rain();
        if (refresh() != OK)
            Die("refresh() failed\n");

        curTime = high_resolution_clock::now();
        elapsed = duration_cast<nanoseconds>(curTime - prevTime);
        if (elapsed >= targetPeriod) {
            calcDelay = nanoseconds(0);
        } else {
            calcDelay = nanoseconds(targetPeriod - elapsed);
        }
        curDelay = (7 * prevDelay + calcDelay) / 8;
        std::this_thread::sleep_for(curDelay);
        prevTime = curTime;
        prevDelay = curDelay;
    }
}

int main(int argc, char *argv[]) {
    ColorMode usrColorMode = ColorMode::INVALID;
    ColorMode colorMode = ColorMode::INVALID;

    // Parse command-line arguments
    Neo::ArgMap args = ParseArgs(argc, argv);

    // Handle help and version options and get out
    if (auto configfile = args.extract('h')) {
        PrintHelp(false, argv[0]);
        exit(0);
    }

    if (auto configfile = args.extract('V')) {
        PrintVersion();
        exit(0);
    }

    // Parse config file, if present
    Neo::ArgMap prefs;
    // Check if a config file was specified in the command-line arguments
    if (auto configfile = args.extract(LongOpts::CONFIGFILE)) {
        std::filesystem::path configPath =
            expand_home(configfile.mapped()).value_or(std::filesystem::path{});
        if (configPath.empty()) {
            Die("Invalid config file path\n");
        }
        prefs = ParsePrefsFile(configPath); 
    } else { // No config file specified, try default ~/.neo
        prefs = ParsePrefsFile();
    }

    // Merge file preferences into command-line arguments, arguments win
    args.merge(prefs);

    // Process color mode before initializing ncurses
    if (auto cmopt = args.extract(LongOpts::COLORMODE)) {
        ProcessColorMode(const_cast<char *>(cmopt.mapped().c_str()),
                         &usrColorMode);
    }

    bool ascii = true;
    char *loc = setlocale(LC_ALL, "");
    if (loc && strcasestr(loc, "UTF") != nullptr)
        ascii = false;

    if (InitCurses(usrColorMode, &colorMode) == ERR)
        return ERR;

    double targetFPS = 60.0;
    bool profiling = false;
    Cloud cloud(colorMode, ascii);


    // Process remaining merged arguments/settings
    for (const auto &[opt, value] : args) {
        ProcessArg(opt, const_cast<char *>(value.c_str()), &cloud, &targetFPS,
                   &profiling, argv[0]);
    }

    cloud.InitChars();
    cloud.Reset();

    if (profiling)
        Profiler(cloud);
    else
        MainLoop(cloud, targetFPS);

    Cleanup();

    return 0;
}

/*
    help.cpp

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

#include <cstdio>
#include <cstdlib>

void PrintHelp(bool bErr, const char *appName) {
    FILE *f = bErr ? stderr : stdout;
    if (!appName || appName[0] == '\0')
        appName = "neo";

    fprintf(f, "Usage: %s [OPTIONS]\n", appName);
    fprintf(f, "\n");
    fprintf(f, "Simulate the digital rain from \"The Matrix\"\n");
    fprintf(f, "\n");
    fprintf(f, "Options:\n");
    fprintf(f, "  -a, --async            asynchronous scroll speed\n");
    fprintf(f, "  -b, --bold=NUM         control character boldness\n");
    fprintf(f, "  -C, --colorfile=FILE   read the colors from a file\n");
    fprintf(f, "  -c, --color=COLOR      select the foreground text color\n");
    fprintf(
        f,
        "  -D, --defaultbg        use the default terminal background color\n");
    fprintf(f, "  -d, --density=NUM      set the density of droplets\n");
    fprintf(f, "  -F, --fullwidth        use two columns per character\n");
    fprintf(
        f, "  -f, --fps=NUM          set the frames per second target/limit\n");
    fprintf(f, "  -G, --glitchpct=NUM    set the percentage of screen chars "
               "that glitch\n");
    fprintf(f,
            "  -g, --glitchms=NUM1,2  control how often characters glitch\n");
    fprintf(f, "  -h, --help             show this help message\n");
    fprintf(f, "  -l, --lingerms=NUM1,2  control how long characters linger "
               "after scrolling\n");
    fprintf(f, "  -M, --shadingmode=NUM  set the shading mode\n");
    fprintf(f, "  -m, --message=STR      display a message\n");
    fprintf(f, "  -p, --profile          enable profiling mode\n");
    fprintf(f, "  -r, --rippct=NUM       set the percentage of droplets that "
               "die early\n");
    fprintf(
        f,
        "  -S, --speed=NUM        set the scroll speed in chars per second\n");
    fprintf(f, "  -s, --screensaver      exit on the first key press\n");
    fprintf(f, "  -V, --version          print the version\n");
    fprintf(f, "      --chars=NUM1,2     use a range of unicode chars\n");
    fprintf(f, "      --charset=STR      set the character set\n");
    fprintf(f, "      --colormode=NUM    set the color mode\n");
    fprintf(f,
            "      --maxdpc=NUM       set the maximum droplets per column\n");
    fprintf(f, "      --noglitch         disable character glitching\n");
    fprintf(
        f,
        "      --shortpct=NUM     set the percentage of shortened droplets\n");
    fprintf(
        f,
        "      --configfile=FILE  specify an alternate configuration file\n");
    fprintf(f, "\n");
    fprintf(f, "See the manual page for more info: man neo\n");
    exit(bErr ? 1 : 0);
}

void PrintVersion() {
#ifndef __INTELLISENSE__
    printf("neo %s\n", VERSION);
#endif
    printf("Built on %s\n", __DATE__);
    printf(
        "Copyright (C) 2021 Stewart Reive\n"
        "Copyright (C) 2026 Adam Schumacher\n"
        "License GPLv3+: GNU GPL version 3 or later "
        "<https://gnu.org/licenses/gpl.html>.\n"
        "This is free software: you are free to change and redistribute it.\n"
        "There is NO WARRANTY, to the extent permitted by law.\n");
    printf("This program is not affiliated with \"The Matrix\",\n"
           "Warner Bros. Entertainment Inc., Village Roadshow Pictures, Silver "
           "Pictures,\n"
           "nor any of their parent companies, subsidiaries, partners, or "
           "affiliates.\n");
    exit(0);
}
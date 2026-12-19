/*
    cleanup.cpp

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

#include "cleanup.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#ifdef HAVE_NCURSESW_H
    #include <ncursesw/ncurses.h>
#else
    #include <ncurses.h>
#endif

using namespace std;

bool cursesInit = false;
    
void Cleanup() {
    if (cursesInit) {
        endwin();
    }
    cursesInit = false;
}

void Die(const char* fmtStr, ...) {
    Cleanup();
    va_list vargs;
    va_start(vargs, fmtStr);
    vfprintf(stderr, fmtStr, vargs);
    va_end(vargs);
    exit(1);
}

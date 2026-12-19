/*
    cleanup.h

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

#pragma once

#ifndef CLEANUP_H
#define CLEANUP_H

/**************************************
 *         External Variables         *
 *************************************/

extern bool cursesInit;

/**************************************
 *             Functions              *
 *************************************/

void Cleanup();

// Print a message to stderr and exit neo with RETVAL=1
void Die(const char *fmtStr, ...);

#endif // CLEANUP_H
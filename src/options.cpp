/*
    options.cpp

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

#include "options.h"
#include "color.h"
#include "help.h"

bool screensaver = false;

vector<wchar_t> ParseUserChars(char* argStr) {
    vector<wchar_t> output;
    char* nextStr;
    int index = 1;
    wchar_t uniChar;

    while (*argStr) {
        uniChar = static_cast<wchar_t>(strtol(argStr, &nextStr, 16));
        if (!uniChar || uniChar > 0x10FFFF)
            Die("Invalid unicode char at index %d\n", index);

        output.push_back(uniChar);
        if (*nextStr)
            nextStr++; // skip the comma
        argStr = nextStr;
        index++;
    }

    return output;
}

void ProcessArg(int opt, char* optarg, Cloud* pCloud, double* targetFPS, bool* profiling, char* appname) {
    switch (opt) {
    case LongOpts::CHARSET: {
        if (strcasecmp(optarg, "ascii") == 0) {
            pCloud->SetCharset(Charset::DEFAULT);
        } else if (strcasecmp(optarg, "extended") == 0) {
            pCloud->SetCharset(Charset::EXTENDED_DEFAULT);
        } else if (strcasecmp(optarg, "english") == 0) {
            pCloud->SetCharset(Charset::ENGLISH_LETTERS);
        } else if (strcasecmp(optarg, "digits") == 0 ||
                    strcasecmp(optarg, "dec") == 0 ||
                    strcasecmp(optarg, "decimal") == 0) {
            pCloud->SetCharset(Charset::ENGLISH_DIGITS);
        } else if (strcasecmp(optarg, "punc") == 0) {
            pCloud->SetCharset(Charset::ENGLISH_PUNCTUATION);
        } else if (strcasecmp(optarg, "bin") == 0 ||
                    strcasecmp(optarg, "binary") == 0) {
            pCloud->SetCharset(Charset::BINARY);
        } else if (strcasecmp(optarg, "hex") == 0 ||
                    strcasecmp(optarg, "hexadecimal") == 0) {
            pCloud->SetCharset(Charset::HEX);
        } else if (strcasecmp(optarg, "katakana") == 0) {
            pCloud->SetCharset(Charset::KATAKANA);
        } else if (strcasecmp(optarg, "greek") == 0) {
            pCloud->SetCharset(Charset::GREEK);
        } else if (strcasecmp(optarg, "cyrillic") == 0) {
            pCloud->SetCharset(Charset::CYRILLIC);
        } else if (strcasecmp(optarg, "arabic") == 0) {
            pCloud->SetCharset(Charset::ARABIC);
        } else if (strcasecmp(optarg, "hebrew") == 0) {
            pCloud->SetCharset(Charset::HEBREW);
        } else if (strcasecmp(optarg, "devanagari") == 0) {
            pCloud->SetCharset(Charset::DEVANAGARI);
        } else if (strcasecmp(optarg, "braille") == 0) {
            pCloud->SetCharset(Charset::BRAILLE);
        } else if (strcasecmp(optarg, "runic") == 0) {
            pCloud->SetCharset(Charset::RUNIC);
        } else {
            Die("Unsupported charset specified: %s\n", optarg);
        }
        break;
    }
    case 'a':
        pCloud->SetAsync(true);
        pCloud->SetColumnSpeeds();
        pCloud->UpdateDropletSpeeds();
        break;
    case 'b': {
        const int bmi = atoi(optarg);
        if (bmi >= static_cast<int>(Cloud::BoldMode::INVALID) || bmi < 0)
            Die("-b/--bold option must be 0, 1, or 2\n");

        const Cloud::BoldMode bm = static_cast<Cloud::BoldMode>(bmi);
        pCloud->SetBoldMode(bm);
        break;
    }
    case 'C': {
        vector<ColorContent> usrColors = ParseColorFile(optarg);
        pCloud->SetUserColors(std::move(usrColors));
        pCloud->SetColor(Color::USER);
        break;
    }
    case 'c':
        if (strcasecmp(optarg, "green") == 0) {
            pCloud->SetColor(Color::GREEN);
        } else if (strcasecmp(optarg, "green2") == 0) {
            pCloud->SetColor(Color::GREEN2);
        } else if (strcasecmp(optarg, "green3") == 0) {
            pCloud->SetColor(Color::GREEN3);
        } else if (strcasecmp(optarg, "yellow") == 0) {
            pCloud->SetColor(Color::YELLOW);
        } else if (strcasecmp(optarg, "orange") == 0) {
            pCloud->SetColor(Color::ORANGE);
        } else if (strcasecmp(optarg, "red") == 0) {
            pCloud->SetColor(Color::RED);
        } else if (strcasecmp(optarg, "blue") == 0) {
            pCloud->SetColor(Color::BLUE);
        } else if (strcasecmp(optarg, "cyan") == 0) {
            pCloud->SetColor(Color::CYAN);
        } else if (strcasecmp(optarg, "gold") == 0) {
            pCloud->SetColor(Color::GOLD);
        } else if (strcasecmp(optarg, "rainbow") == 0) {
            pCloud->SetColor(Color::RAINBOW);
        } else if (strcasecmp(optarg, "purple") == 0) {
            pCloud->SetColor(Color::PURPLE);
        } else if (strcasecmp(optarg, "pink") == 0) {
            pCloud->SetColor(Color::PINK);
        } else if (strcasecmp(optarg, "pink2") == 0) {
            pCloud->SetColor(Color::PINK2);
        } else if (strcasecmp(optarg, "vaporwave") == 0) {
            pCloud->SetColor(Color::VAPORWAVE);
        } else if (strcasecmp(optarg, "gray") == 0) {
            pCloud->SetColor(Color::GRAY);
        } else {
            Die("Invalid color specified: %s\n", optarg);
        }
        break;
    case 'D': {
        pCloud->SetDefaultBackground();
        pCloud->SetColor(pCloud->GetColor());
        break;
    }
    case 'd': {
        const float density = atof(optarg);
        if (density <= 0.0f || density >= 100.0f)
            Die("-d/--density must be greater than 0 and less than 100.0\n");

        pCloud->SetDropletDensity(density);
        break;
    }
    case 'f': {
        *targetFPS = atof(optarg);
        if (*targetFPS <= 0.0) {
            Die("-f/--fps option must be greater than 0\n");
        }
        break;
    }
    case 'F': {
        pCloud->SetFullWidth();
        break;
    }
    case 'g': {
        char* nextStr;
        const long int low_ms = strtol(optarg, &nextStr, 10);
        if (!nextStr || *nextStr == '\0' || *(nextStr+1) == '\0')
            Die("Invalid -g/--glitchms option\n");

        nextStr++;
        const long int high_ms = strtol(nextStr, nullptr, 10);
        if (low_ms <= 0 || high_ms <= 0 || low_ms > high_ms || high_ms > 0xFFFFU)
            Die("Invalid -g/--glitchms option\n");

        pCloud->SetGlitchTimes(static_cast<uint16_t>(low_ms), static_cast<uint16_t>(high_ms));
        break;
    }
    case 'G': {
        const float gpct = atof(optarg);
        if (gpct < 0.0f || gpct > 100.0f)
            Die("-G/--glitchpct must be between 0 and 100.0 inclusive\n");

        pCloud->SetGlitchPct(gpct / 100.0f);
        break;
    }
    case 'h':
        Cleanup();
        PrintHelp(false, appname);
        break;
    case 'l': {
        char* nextStr;
        const long int low_ms = strtol(optarg, &nextStr, 10);
        if (!nextStr || *nextStr == '\0' || *(nextStr+1) == '\0')
            Die("Invalid -l/--lingerms option\n");

        nextStr++;
        const long int high_ms = strtol(nextStr, nullptr, 10);
        if (low_ms <= 0 || high_ms <= 0 || low_ms > high_ms || high_ms > 0xFFFFU)
            Die("Invalid -l/--lingerms option\n");

        pCloud->SetLingerTimes(static_cast<uint16_t>(low_ms), static_cast<uint16_t>(high_ms));

        break;
    }
    case 'M': {
        const int smi = atoi(optarg);
        if (smi >= static_cast<int>(Cloud::ShadingMode::INVALID) || smi < 0)
            Die("-M/--shadingmode must be 0 or 1\n");

        const Cloud::ShadingMode sm = static_cast<Cloud::ShadingMode>(smi);
        pCloud->SetShadingMode(sm);
        break;
    }
    case 'm':
        pCloud->SetMessage(optarg);
        break;
    case 'p':
        *profiling = true;
        break;
    case 'r': {
        const float pct = atof(optarg);
        if (pct < 0.0f || pct > 100.0f)
            Die("-r/--rippct must be between 0 and 100.0 inclusive\n");

        pCloud->SetDieEarlyPct(pct / 100.0f);
        break;
    }
    case 's':
        screensaver = true;
        break;
    case 'S': {
        const float cps = atof(optarg);
        if (cps <= 0.0f || cps > 1000000.0f)
            Die("-S/--speed must be greater than 0 and less than 1000000\n");

        pCloud->SetCharsPerSec(cps);
        break;
    }
    case 't':
        break; // handled by ParseArgsEarly()
    case 'V':
        Cleanup();
        PrintVersion();
        break;
    case LongOpts::CHARS: {
        vector<wchar_t> uniChars = ParseUserChars(optarg);
        const size_t numChars = uniChars.size();
        if (numChars % 2)
            Die("--chars: odd number of unicode chars given (must be even)\n");

        for (size_t chIdx = 0; chIdx < numChars; chIdx += 2) {
            pCloud->AddChars(uniChars[chIdx], uniChars[chIdx+1]);
        }
        break;
    }
    case LongOpts::COLORMODE:
        break; // handled by ParseArgsEarly()
    case LongOpts::MAXDPC: {
        const long maxdpc = strtol(optarg, nullptr, 10);
        if (maxdpc < 1 || maxdpc > 3)
            Die("--maxdpc must be 1, 2, or 3\n");

        pCloud->SetMaxDropletsPerColumn(static_cast<uint8_t>(maxdpc));
        break;
    }
    case LongOpts::NOGLITCH:
        pCloud->SetGlitchy(false);
        pCloud->SetGlitchPct(0.0f);
        pCloud->SetGlitchTimes(0xFFFFU, 0xFFFFU);
        break;
    case LongOpts::SHORTPCT: {
        const float pct = atof(optarg);
        if (pct < 0.0f || pct > 100.0f)
            Die("--shortpct must be between 0 and 100.0 inclusive\n");

        pCloud->SetShortPct(pct / 100.0f);
        break;
    }
    case '?':
    default:
        Cleanup();
        if (optopt) {
            fprintf(stderr, "Invalid/malformed option: -%c\n", optopt);
        } else {
            fprintf(stderr, "Bad command line option\n");
        }
        PrintHelp(true, appname);
        break;
    }
}

void ProcessColorMode(char* optarg, ColorMode* pUsrColorMode) {
    const long int mode = strtol(optarg, nullptr, 10);
        if (mode == 0) {
            *pUsrColorMode = ColorMode::MONO;
        } else if (mode == 16) {
            *pUsrColorMode = ColorMode::COLOR16;
        } else if (mode == 32) {
            *pUsrColorMode = ColorMode::TRUECOLOR;
        } else if (mode == 256) {
            *pUsrColorMode = ColorMode::COLOR256;
        } else {
            Die("--colormode must be one of 0, 16, 32, or 256\n");
        }
}

// Parse arguments before ncurses is initialized
void ParseArgsEarly(int argc, char* argv[], ColorMode* pUsrColorMode) {
    int opt;
    while ((opt = getopt_long(argc, argv, optstring, long_options, nullptr)) != -1) {
        if (opt != LongOpts::COLORMODE)
            continue;

        ProcessColorMode(optarg, pUsrColorMode);
        // const long int mode = strtol(optarg, nullptr, 10);
        // if (mode == 0) {
        //     *pUsrColorMode = ColorMode::MONO;
        // } else if (mode == 16) {
        //     *pUsrColorMode = ColorMode::COLOR16;
        // } else if (mode == 32) {
        //     *pUsrColorMode = ColorMode::TRUECOLOR;
        // } else if (mode == 256) {
        //     *pUsrColorMode = ColorMode::COLOR256;
        // } else {
        //     Die("--colormode must be one of 0, 16, 32, or 256\n");
        // }
    }
}

std::unordered_map<int, std::string> ParseArgs(int argc, char* argv[]) {
    std::unordered_map<int, std::string> args;
    optind = 1;
    int opt;

    while ((opt = getopt_long(argc, argv, optstring, long_options, nullptr)) != -1) {
        args.insert_or_assign(opt, std::string(optarg));
        // ProcessArg(opt, optarg, pCloud, targetFPS, profiling, argv[0]);
    }
    return args;
}
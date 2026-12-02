#!/usr/bin/env python3

###########################################################################
#   fheroes2: https://github.com/ihhub/fheroes2                           #
#   Copyright (C) 2026                                                    #
#                                                                         #
#   This program is free software; you can redistribute it and/or modify  #
#   it under the terms of the GNU General Public License as published by  #
#   the Free Software Foundation; either version 2 of the License, or     #
#   (at your option) any later version.                                   #
#                                                                         #
#   This program is distributed in the hope that it will be useful,       #
#   but WITHOUT ANY WARRANTY; without even the implied warranty of        #
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         #
#   GNU General Public License for more details.                          #
#                                                                         #
#   You should have received a copy of the GNU General Public License     #
#   along with this program; if not, write to the                         #
#   Free Software Foundation, Inc.,                                       #
#   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             #
###########################################################################
"""Audit Shogun coverage in C++ switches that have cases for the original races."""

import re
from bisect import bisect_left
from pathlib import Path

SOURCE_ROOT = Path(__file__).resolve().parents[2] / "src" / "fheroes2"
ORIGINAL_RACES = frozenset(("KNGT", "BARB", "SORC", "WRLK", "WZRD", "NECR"))
LITERALS_AND_COMMENTS = re.compile(
    r"(?<![\w.])(?:\d|\.\d)(?:[eEpP][+-]|[\w.]|'(?=[\w]))*"
    r'|R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)"'
    r'|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/',
    re.DOTALL,
)
RACE_CASE = r"\bcase\s+(?:(?:::\s*)?Race\s*::\s*)?(?P<race>KNGT|BARB|SORC|WRLK|WZRD|NECR|SHOGUN)\s*:"
TOKENS = re.compile(r"\bswitch\b|" + RACE_CASE + r"|[(){}]")
# A conditional expression which replaces the Shogun by the Knight, e.g. "race == Race::SHOGUN ? Race::KNGT : race".
# The Shogun must have its own value or must be handled explicitly instead.
KNIGHT_SUBSTITUTION = re.compile(r"\bSHOGUN\b[^;{}?]*\?\s*(?:(?:::\s*)?Race\s*::\s*)?KNGT\b")
EXEMPT_SWITCHES = {
    (
        "editor/editor_map_specs_window.cpp",
        "race",
        ORIGINAL_RACES,
    ): "The editor only displays races supported by the map format.",
    (
        "game/game_campaign.cpp",
        "hero->GetRace()",
        frozenset(("NECR", "WRLK", "BARB")),
    ): "The scripted campaign army replacements apply to specific original races.",
}


def race_switches(source: str):
    code = LITERALS_AND_COMMENTS.sub(lambda match: re.sub(r"[^\n]", " ", match[0]), source)
    tokens = list(TOKENS.finditer(code))
    line_breaks = [match.start() for match in re.finditer("\n", code)]
    opening_braces = {}
    open_scopes = []
    open_switches = []

    for index, token in enumerate(tokens):
        if token[0] == "switch" and index + 1 < len(tokens) and tokens[index + 1][0] == "(":
            depth = 1
            end = index + 2
            while depth and end < len(tokens):
                depth += (tokens[end][0] == "(") - (tokens[end][0] == ")")
                end += 1
            if end < len(tokens) and tokens[end][0] == "{":
                selector = re.sub(r"\s+", "", code[tokens[index + 1].end() : tokens[end - 1].start()])
                opening_braces[end] = (selector, bisect_left(line_breaks, token.start()) + 1, set())
        elif token[0] == "{":
            switch = opening_braces.get(index)
            open_scopes.append(switch)
            if switch is not None:
                open_switches.append(switch)
        elif token[0] == "}" and open_scopes:
            switch = open_scopes.pop()
            if switch is not None:
                open_switches.pop()
                if switch[2]:
                    yield switch
        elif token["race"] and open_switches:
            open_switches[-1][2].add(token["race"])


def knight_substitutions(source: str):
    code = LITERALS_AND_COMMENTS.sub(lambda match: re.sub(r"[^\n]", " ", match[0]), source)
    for match in KNIGHT_SUBSTITUTION.finditer(code):
        yield code.count("\n", 0, match.start()) + 1


def main() -> int:
    unused_exemptions = set(EXEMPT_SWITCHES)
    covered = 0
    errors = []
    for path in sorted(SOURCE_ROOT.rglob("*")):
        if path.suffix not in (".cpp", ".h"):
            continue
        source = path.read_text(encoding="utf-8")
        name = path.relative_to(SOURCE_ROOT).as_posix()
        for line in knight_substitutions(source):
            errors.append(f"{name}:{line}: the Shogun is replaced by the Knight")
        if "switch" not in source or "case" not in source:
            continue
        for selector, line, races in race_switches(source):
            original_cases = races & ORIGINAL_RACES
            if not original_cases:
                continue
            exemption = (name, selector, frozenset(original_cases))
            if exemption in unused_exemptions and "SHOGUN" not in races:
                unused_exemptions.remove(exemption)
            elif "SHOGUN" not in races:
                errors.append(f"{name}:{line}: switch ({selector}) has no Shogun case")
            else:
                covered += 1

    for name, selector, races in sorted(unused_exemptions, key=lambda entry: (entry[0], entry[1])):
        errors.append(f"{name}: unused exemption for switch ({selector}) with {', '.join(sorted(races))}")
    for error in errors:
        print(error)
    print(f"Race switches covered: {covered}; exempt: {len(EXEMPT_SWITCHES) - len(unused_exemptions)}; errors: {len(errors)}")
    return int(bool(errors) or covered == 0)


if __name__ == "__main__":
    raise SystemExit(main())

/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#pragma once

#include <vector>

#include "bin_info.h"

namespace fheroes2
{
    class Sprite;

    // Assets of monsters which don't exist in the original game. They are stored in a separate H2D file
    // so that "resurrection.h2d" remains the same as the one in the original project.
    namespace ExtensionMonsters
    {
        // Reads and verifies all assets. Throws std::logic_error if the file is missing or its contents are invalid.
        class Initializer
        {
        public:
            Initializer();
            Initializer( const Initializer & ) = delete;
            Initializer & operator=( const Initializer & ) = delete;

            ~Initializer() = default;
        };

        bool isExtensionMonster( const int monsterId );

        // The functions below return empty or invalid results if the assets have not been loaded.
        Bin_Info::MonsterAnimInfo getAnimInfo( const int monsterId );

        std::vector<Sprite> getBattleImages( const int monsterId );
        std::vector<Sprite> getPortraitImages( const int monsterId );

        // These functions put images into the slots of the given collections of original images
        // which correspond to the extension monsters.
        void addAdventureMapImages( std::vector<Sprite> & images );
        void addArmyIcons( std::vector<Sprite> & images );
    }
}

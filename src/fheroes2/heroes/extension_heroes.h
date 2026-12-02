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

namespace fheroes2
{
    class Sprite;

    // Assets of heroes which don't exist in the original game. They are stored in the same H2D file as the assets of
    // the extension monsters so that "resurrection.h2d" remains the same as the one in the original project.
    namespace ExtensionHeroes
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

        // The functions below return empty results if the assets have not been loaded.

        // The portrait which is shown in dialogs. Returns a single image or nothing if the hero has no extension assets.
        std::vector<Sprite> getPortraitImages( const int heroId );

        // Images of a hero on the Adventure Map, in the same order as the images of the original "KNGT32.ICN".
        std::vector<Sprite> getMapImages();

        // The portraits of a captain. Each function returns a single image.
        std::vector<Sprite> getCaptainPortraitImages();
        std::vector<Sprite> getCaptainIconImages();

        // Images of a hero and of a captain on the battlefield, in the same order as the images
        // of the original "CMBTHROK.ICN" and "CMBTCAPK.ICN".
        std::vector<Sprite> getBattleHeroImages();
        std::vector<Sprite> getBattleCaptainImages();

        // Puts small portraits into the slots of the given collection of original small portraits
        // which correspond to the extension heroes.
        void addSmallPortraits( std::vector<Sprite> & images );
    }
}

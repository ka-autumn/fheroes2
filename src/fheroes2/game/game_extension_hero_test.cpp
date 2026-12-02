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

#if defined( WITH_DEBUG )

#include "game_extension_hero_test.h"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "extension_heroes.h"
#include "game_assets.h"
#include "heroes.h"
#include "icn.h"
#include "image.h"
#include "image_tool.h"

namespace
{
    void require( const bool condition, const char * failure )
    {
        if ( !condition ) {
            throw std::runtime_error( failure );
        }
    }

    void verifyAssets()
    {
        const fheroes2::ExtensionHeroes::Initializer initializer;

        for ( const int heroId : { Heroes::GENJURO, Heroes::RYUZO, Heroes::TOMOE, Heroes::SHIRANUI } ) {
            const std::vector<fheroes2::Sprite> portrait = fheroes2::ExtensionHeroes::getPortraitImages( heroId );
            require( portrait.size() == 1 && portrait.front().width() == 101 && portrait.front().height() == 93, "Wrong portrait of a hero" );
        }

        const std::vector<fheroes2::Sprite> captainPortrait = fheroes2::ExtensionHeroes::getCaptainPortraitImages();
        require( captainPortrait.size() == 1 && captainPortrait.front().width() == 101 && captainPortrait.front().height() == 93, "Wrong portrait of a captain" );

        const std::vector<fheroes2::Sprite> captainIcon = fheroes2::ExtensionHeroes::getCaptainIconImages();
        require( captainIcon.size() == 1 && captainIcon.front().width() == 30 && captainIcon.front().height() == 22 && captainIcon.front().x() == 13
                     && captainIcon.front().y() == 5,
                 "Wrong small portrait of a captain" );

        // Heroes of the original game have no extension assets.
        require( fheroes2::ExtensionHeroes::getPortraitImages( Heroes::LORDKILBURN ).empty(), "A hero of the original game has an extension portrait" );

        // The original resources have 56 images of a hero on the Adventure Map, 20 images of a hero on the battlefield and 11 images of a captain.
        const std::vector<fheroes2::Sprite> mapImages = fheroes2::ExtensionHeroes::getMapImages();
        require( mapImages.size() == 56, "Wrong number of Adventure Map images" );
        for ( const fheroes2::Sprite & image : mapImages ) {
            require( !image.empty(), "An Adventure Map image is empty" );
        }

        const std::vector<fheroes2::Sprite> battleHeroImages = fheroes2::ExtensionHeroes::getBattleHeroImages();
        require( battleHeroImages.size() == 20, "Wrong number of battle images of a hero" );

        const std::vector<fheroes2::Sprite> battleCaptainImages = fheroes2::ExtensionHeroes::getBattleCaptainImages();
        require( battleCaptainImages.size() == 11, "Wrong number of battle images of a captain" );

        // The first image of the original resources is not used by the engine.
        for ( size_t i = 1; i < battleHeroImages.size(); ++i ) {
            require( battleHeroImages[i].width() > 1 && battleHeroImages[i].height() > 1, "A battle image of a hero is too small" );
        }
        for ( size_t i = 1; i < battleCaptainImages.size(); ++i ) {
            require( battleCaptainImages[i].width() > 1 && battleCaptainImages[i].height() > 1, "A battle image of a captain is too small" );
        }

        // The original resources have 71 small portraits.
        std::vector<fheroes2::Sprite> icons( 71 );
        fheroes2::ExtensionHeroes::addSmallPortraits( icons );
        require( icons.size() == static_cast<size_t>( Heroes::SHIRANUI ), "Wrong number of small portraits" );
        for ( const int heroId : { Heroes::GENJURO, Heroes::RYUZO, Heroes::TOMOE, Heroes::SHIRANUI } ) {
            const fheroes2::Sprite & icon = icons[static_cast<size_t>( heroId - 1 )];
            require( icon.width() == 30 && icon.height() == 22 && icon.x() == 13 && icon.y() == 5, "Wrong small portrait of a hero" );
        }
    }

    // Draws an image so that the origin used by the renderer is located at the given position. A marker is drawn at the origin.
    void drawAtOrigin( const fheroes2::Sprite & sprite, fheroes2::Image & output, const int32_t originX, const int32_t originY )
    {
        fheroes2::Blit( sprite, output, originX + sprite.x(), originY + sprite.y() );
        fheroes2::Fill( output, originX - 3, originY, 7, 1, 5 );
        fheroes2::Fill( output, originX, originY - 3, 1, 7, 5 );
    }

    void verifyImageIds()
    {
        for ( const int heroId : { Heroes::GENJURO, Heroes::RYUZO, Heroes::TOMOE, Heroes::SHIRANUI } ) {
            const int icnId = ICN::getHeroPortraitIcnId( heroId );
            require( icnId >= ICN::SHOGUN_HERO_PORTRAIT_GENJURO && icnId <= ICN::SHOGUN_HERO_PORTRAIT_SHIRANUI, "A Shogun hero has a wrong portrait" );
        }
    }
}

namespace Game
{
    void saveShogunHeroImages( const std::string & path )
    {
        fheroes2::Image sheet( 640, 480 );
        fheroes2::Fill( sheet, 0, 0, sheet.width(), sheet.height(), 23 );

        // Adventure Map: the images of the Knight and the Shogun on a grid. The first and the middle frames of each direction are shown.
        int32_t x = 30;
        int32_t y = 70;
        for ( const int icnId : { ICN::KNGT32, ICN::SHOGUN_HERO_MAP } ) {
            x = 30;
            for ( const uint32_t index : { 0U, 4U, 9U, 13U, 18U, 22U, 27U, 31U, 36U, 40U, 45U, 50U } ) {
                fheroes2::Fill( sheet, x - 16, y - 54, 32, 64, 20 );
                drawAtOrigin( Assets::getImage( icnId, index ), sheet, x, y );
                x += 50;
            }
            y += 70;
        }

        // Portraits through the same function as the game uses.
        x = 10;
        for ( const int heroId : { Heroes::LORDKILBURN, Heroes::GENJURO, Heroes::RYUZO, Heroes::TOMOE, Heroes::SHIRANUI } ) {
            fheroes2::Blit( Heroes::GetPortrait( heroId, PORT_BIG ), sheet, x, 250 );
            const fheroes2::Sprite & small = Heroes::GetPortrait( heroId, PORT_SMALL );
            fheroes2::Blit( small, sheet, x + small.x(), 350 + small.y() );
            x += 120;
        }

        // Battlefield: the heroes and the captains.
        x = 10;
        for ( const int icnId : { ICN::CMBTHROK, ICN::SHOGUN_HERO_BATTLE } ) {
            for ( const uint32_t index : { 1U, 6U, 10U, 18U } ) {
                drawAtOrigin( Assets::getImage( icnId, index ), sheet, x + 30, 470 );
                x += 60;
            }
        }
        x = 500;
        for ( const int icnId : { ICN::CMBTCAPK, ICN::SHOGUN_CAPTAIN_BATTLE } ) {
            drawAtOrigin( Assets::getImage( icnId, 1 ), sheet, x + 25, 470 );
            x += 60;
        }

        require( fheroes2::Save( sheet, path ), "Cannot save the image" );
    }

    void verifyExtensionHeroes()
    {
        verifyImageIds();
        verifyAssets();
        std::cout << "Extension hero tests passed" << std::endl;
    }
}

#endif

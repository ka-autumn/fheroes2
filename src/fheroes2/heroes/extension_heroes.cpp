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

#include "extension_heroes.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "h2d_file.h"
#include "heroes.h"
#include "image.h"
#include "logging.h"
#include "math_base.h"
#include "settings.h"
#include "system.h"

namespace
{
    const char * const h2dFileName{ "ja_extended.h2d" };
    const char * const layoutFileName{ "shogun_hero_layout.txt" };

    // The key is a hero ID, the value is the part of the names of the files in the H2D file.
    const std::map<int, std::string> extensionHeroes{ { Heroes::GENJURO, "genjuro" },
                                                      { Heroes::RYUZO, "ryuzo" },
                                                      { Heroes::TOMOE, "tomoe" },
                                                      { Heroes::SHIRANUI, "shiranui" } };

    // The numbers of images of the original resources which are replaced by the images of the extension heroes.
    constexpr size_t mapImageCount{ 56 };
    constexpr size_t battleHeroImageCount{ 20 };
    constexpr size_t battleCaptainImageCount{ 11 };

    // Sizes of the original portraits and the position of a small portrait relative to the origin used by the dialogs.
    const fheroes2::Size bigPortraitSize{ 101, 93 };
    const fheroes2::Size smallPortraitSize{ 30, 22 };
    const fheroes2::Point smallPortraitPosition{ 13, 5 };

    // Where the feet of the images are located relative to the origin used by the renderer.
    const fheroes2::Point mapFootPosition{ 16, 5 };
    const fheroes2::Point battleHeroFootPosition{ 0, 1 };
    const fheroes2::Point battleCaptainFootPosition{ 0, -1 };

    constexpr int maximumFootCoordinate{ 999 };

    struct HeroAssets
    {
        fheroes2::Sprite bigPortrait;
        fheroes2::Sprite smallPortrait;
    };

    struct Layout
    {
        fheroes2::Point mapFoot;
        fheroes2::Point battleHeroFoot;
        fheroes2::Point battleCaptainFoot;
    };

    std::map<int, HeroAssets> loadedHeroAssets;
    std::vector<fheroes2::Sprite> loadedMapImages;
    std::vector<fheroes2::Sprite> loadedBattleHeroImages;
    std::vector<fheroes2::Sprite> loadedBattleCaptainImages;
    fheroes2::Sprite loadedCaptainPortrait;
    fheroes2::Sprite loadedCaptainIcon;

    [[noreturn]] void reportError( const std::string & message )
    {
        const std::string errorMessage{ "Invalid '" + std::string( h2dFileName ) + "' file: " + message };

        VERBOSE_LOG( errorMessage )
        throw std::logic_error( errorMessage );
    }

    std::string getFrameFileName( const std::string & prefix, const size_t frameId )
    {
        std::string number = std::to_string( frameId );
        number.insert( 0, 3 - std::min<size_t>( 3, number.size() ), '0' );

        return prefix + '_' + number + ".image";
    }

    fheroes2::Sprite readImage( fheroes2::H2DReader & reader, const std::string & name )
    {
        fheroes2::Sprite image;
        if ( !fheroes2::readImageFromH2D( reader, name, image ) || image.empty() ) {
            reportError( "image '" + name + "' is missing or broken." );
        }

        return image;
    }

    Layout parseLayout( const std::string & text )
    {
        const std::map<std::string, fheroes2::Point Layout::*> keys{ { "map_foot", &Layout::mapFoot },
                                                                     { "battle_hero_foot", &Layout::battleHeroFoot },
                                                                     { "battle_captain_foot", &Layout::battleCaptainFoot } };

        Layout layout;
        std::set<std::string> usedKeys;
        std::istringstream stream( text );
        std::string line;
        int lineNumber = 0;

        while ( std::getline( stream, line ) ) {
            ++lineNumber;

            std::istringstream lineStream( line.substr( 0, line.find( '#' ) ) );
            std::string key;
            if ( !( lineStream >> key ) ) {
                // An empty line or a comment.
                continue;
            }

            const std::string location = "'" + std::string( layoutFileName ) + "', line " + std::to_string( lineNumber ) + ": ";

            const auto iter = keys.find( key );
            if ( iter == keys.end() ) {
                reportError( location + "unknown key '" + key + "'." );
            }

            if ( !usedKeys.insert( key ).second ) {
                reportError( location + "'" + key + "' is defined more than once." );
            }

            int x = 0;
            int y = 0;
            std::string rest;
            if ( !( lineStream >> x >> y ) || ( lineStream >> rest ) || x < 0 || y < 0 || x > maximumFootCoordinate || y > maximumFootCoordinate ) {
                reportError( location + "'" + key + "' requires two numbers between 0 and 999." );
            }

            layout.*( iter->second ) = { x, y };
        }

        for ( const auto & [key, member] : keys ) {
            if ( usedKeys.count( key ) == 0 ) {
                reportError( "'" + std::string( layoutFileName ) + "': '" + key + "' is not defined." );
            }
        }

        return layout;
    }

    void checkSize( const fheroes2::Sprite & image, const fheroes2::Size & size, const std::string & name )
    {
        if ( image.width() != size.width || image.height() != size.height ) {
            reportError( "image '" + name + "' must be " + std::to_string( size.width ) + 'x' + std::to_string( size.height ) + " pixels." );
        }
    }

    // The images in the lists of the original resources which are not used by the engine are replaced by transparent ones.
    fheroes2::Sprite createDummyImage()
    {
        fheroes2::Sprite image( 1, 1 );
        image.reset();
        return image;
    }

    std::vector<fheroes2::Sprite> readFrames( fheroes2::H2DReader & reader, const std::string & prefix, const size_t imageCount, const fheroes2::Point & foot,
                                              const fheroes2::Point & footPosition, const bool isFirstImageDummy )
    {
        std::vector<fheroes2::Sprite> images;
        images.reserve( imageCount );

        for ( size_t i = 0; i < imageCount; ++i ) {
            if ( i == 0 && isFirstImageDummy ) {
                images.push_back( createDummyImage() );
                continue;
            }

            fheroes2::Sprite image = readImage( reader, getFrameFileName( prefix, i ) );
            image.setPosition( footPosition.x - foot.x, footPosition.y - foot.y );
            images.push_back( std::move( image ) );
        }

        return images;
    }

    bool getH2DFilePath( std::string & path )
    {
#if defined( MACOS_APP_BUNDLE )
        return Settings::findFile( "h2d", h2dFileName, path );
#else
        return Settings::findFile( System::concatPath( "files", "data" ), h2dFileName, path );
#endif
    }
}

namespace fheroes2::ExtensionHeroes
{
    Initializer::Initializer()
    {
        std::string filePath;
        if ( !getH2DFilePath( filePath ) ) {
            reportError( "the file was not found." );
        }

        H2DReader reader;
        if ( !reader.open( filePath ) ) {
            reportError( "'" + filePath + "' cannot be opened." );
        }

        const std::vector<uint8_t> layoutData = reader.getFile( layoutFileName );
        if ( layoutData.empty() ) {
            reportError( "'" + std::string( layoutFileName ) + "' is missing." );
        }

        const Layout layout = parseLayout( { layoutData.begin(), layoutData.end() } );

        std::map<int, HeroAssets> heroAssets;
        for ( const auto & [heroId, name] : extensionHeroes ) {
            HeroAssets & assets = heroAssets[heroId];

            const std::string bigPortraitName = "shogun_hero_portrait_" + name + ".image";
            assets.bigPortrait = readImage( reader, bigPortraitName );
            checkSize( assets.bigPortrait, bigPortraitSize, bigPortraitName );
            assets.bigPortrait.setPosition( 0, 0 );

            const std::string smallPortraitName = "shogun_hero_icon_" + name + ".image";
            assets.smallPortrait = readImage( reader, smallPortraitName );
            checkSize( assets.smallPortrait, smallPortraitSize, smallPortraitName );
            assets.smallPortrait.setPosition( smallPortraitPosition.x, smallPortraitPosition.y );
        }

        // The images of the heroes and of the captains are shared by all extension heroes of the race.
        std::vector<Sprite> mapImages = readFrames( reader, "shogun_hero_map", mapImageCount, layout.mapFoot, mapFootPosition, false );
        std::vector<Sprite> battleHeroImages = readFrames( reader, "shogun_hero_battle", battleHeroImageCount, layout.battleHeroFoot, battleHeroFootPosition, true );
        std::vector<Sprite> battleCaptainImages
            = readFrames( reader, "shogun_captain_battle", battleCaptainImageCount, layout.battleCaptainFoot, battleCaptainFootPosition, true );

        const std::string captainPortraitName = "shogun_captain_portrait.image";
        Sprite captainPortrait = readImage( reader, captainPortraitName );
        checkSize( captainPortrait, bigPortraitSize, captainPortraitName );
        captainPortrait.setPosition( 0, 0 );

        const std::string captainIconName = "shogun_captain_icon.image";
        Sprite captainIcon = readImage( reader, captainIconName );
        checkSize( captainIcon, smallPortraitSize, captainIconName );
        captainIcon.setPosition( smallPortraitPosition.x, smallPortraitPosition.y );

        loadedCaptainPortrait = std::move( captainPortrait );
        loadedCaptainIcon = std::move( captainIcon );
        loadedHeroAssets = std::move( heroAssets );
        loadedMapImages = std::move( mapImages );
        loadedBattleHeroImages = std::move( battleHeroImages );
        loadedBattleCaptainImages = std::move( battleCaptainImages );
    }

    std::vector<Sprite> getPortraitImages( const int heroId )
    {
        const auto iter = loadedHeroAssets.find( heroId );
        return iter == loadedHeroAssets.end() ? std::vector<Sprite>{} : std::vector<Sprite>{ iter->second.bigPortrait };
    }

    std::vector<Sprite> getCaptainPortraitImages()
    {
        return loadedCaptainPortrait.empty() ? std::vector<Sprite>{} : std::vector<Sprite>{ loadedCaptainPortrait };
    }

    std::vector<Sprite> getCaptainIconImages()
    {
        return loadedCaptainIcon.empty() ? std::vector<Sprite>{} : std::vector<Sprite>{ loadedCaptainIcon };
    }

    std::vector<Sprite> getMapImages()
    {
        return loadedMapImages;
    }

    std::vector<Sprite> getBattleHeroImages()
    {
        return loadedBattleHeroImages;
    }

    std::vector<Sprite> getBattleCaptainImages()
    {
        return loadedBattleCaptainImages;
    }

    void addSmallPortraits( std::vector<Sprite> & images )
    {
        for ( const auto & [heroId, assets] : loadedHeroAssets ) {
            // Since hero IDs start from 1, the image of a hero is located at the position which is less than the ID by 1.
            const size_t index = static_cast<size_t>( heroId - 1 );
            if ( images.size() <= index ) {
                images.resize( index + 1 );
            }

            images[index] = assets.smallPortrait;
        }
    }
}

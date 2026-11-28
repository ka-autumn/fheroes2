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

#include "extension_monsters.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "battle_cell.h"
#include "h2d_file.h"
#include "image.h"
#include "logging.h"
#include "math_base.h"
#include "monster.h"
#include "settings.h"
#include "system.h"

namespace
{
    const char * const h2dFileName{ "ja_extended.h2d" };

    // Adventure Map images have 9 frames per monster: a standing frame, 6 frames of animation and 2 attack frames.
    constexpr size_t mapFrameCount{ 9 };

    // Where the feet of an Adventure Map image are located relative to the origin used by the renderer.
    const fheroes2::Point mapFootPosition{ -10, 2 };

    // Where the bottom center of a portrait is located relative to the origin used by the dialogs.
    const fheroes2::Point portraitFootPosition{ 45, 89 };

    constexpr uint32_t maximumIdleAnimations{ 5 };
    constexpr int maximumFrameId{ 999 };

    struct MonsterAssets
    {
        std::vector<fheroes2::Sprite> battleImages;
        std::vector<fheroes2::Sprite> mapImages;
        fheroes2::Sprite armyIcon;
        fheroes2::Sprite portrait;
        Bin_Info::MonsterAnimInfo animInfo;
    };

    // The key is a monster ID, the value is the prefix of the names of the files in the H2D file.
    const std::map<int, std::string> extensionMonsters{ { Monster::SAMURAI, "samurai" } };

    std::map<int, MonsterAssets> loadedAssets;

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

    struct AnimDefinition
    {
        fheroes2::Point battleFoot;
        fheroes2::Point mapFoot;
        fheroes2::Point portraitFoot;

        Bin_Info::MonsterAnimInfo info;

        // The number of battle images required by the definition.
        size_t battleImageCount{ 0 };
    };

    AnimDefinition parseAnimDefinition( const std::string & text, const std::string & fileName )
    {
        using Anim = Bin_Info::MonsterAnimInfo;

        const std::map<std::string, Anim::ANIM_TYPE> sequenceNames{ { "static", Anim::STATIC },
                                                                    { "move", Anim::MOVE_MAIN },
                                                                    { "death", Anim::DEATH },
                                                                    { "wince", Anim::WINCE_UP },
                                                                    { "wince_end", Anim::WINCE_END },
                                                                    { "attack_top", Anim::ATTACK1 },
                                                                    { "attack_top_end", Anim::ATTACK1_END },
                                                                    { "attack_front", Anim::ATTACK2 },
                                                                    { "attack_front_end", Anim::ATTACK2_END },
                                                                    { "attack_bottom", Anim::ATTACK3 },
                                                                    { "attack_bottom_end", Anim::ATTACK3_END } };

        AnimDefinition definition;
        Anim & info = definition.info;
        info.animationFrames.resize( Anim::SHOOT3_END + 1 );
        // Horizontal offsets exist for movement sequences only. All of them precede the standing sequence.
        info.frameXOffset.resize( Anim::STATIC );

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

            const std::string location = "'" + fileName + "', line " + std::to_string( lineNumber ) + ": ";

            if ( key != "idle" && !usedKeys.insert( key ).second ) {
                reportError( location + "'" + key + "' is defined more than once." );
            }

            float idlePriority = 0;
            if ( key == "idle" && ( !( lineStream >> idlePriority ) || idlePriority <= 0 ) ) {
                reportError( location + "'idle' must start with a positive priority." );
            }

            std::vector<int> values;
            int value = 0;
            while ( lineStream >> value ) {
                values.push_back( value );
            }

            if ( !lineStream.eof() || values.empty() ) {
                reportError( location + "a list of integer numbers is expected." );
            }

            const auto requireCount = [&values, &location, &key]( const size_t count ) {
                if ( values.size() != count ) {
                    reportError( location + "'" + key + "' requires " + std::to_string( count ) + " number(s)." );
                }
            };

            const auto addFrames = [&definition, &values, &location]() {
                for ( const int frameId : values ) {
                    if ( frameId < 0 || frameId > maximumFrameId ) {
                        reportError( location + "frame numbers must be between 0 and 999." );
                    }

                    definition.battleImageCount = std::max( definition.battleImageCount, static_cast<size_t>( frameId ) + 1 );
                }
            };

            if ( key == "idle" ) {
                if ( info.idleAnimationCount >= maximumIdleAnimations ) {
                    reportError( location + "too many idle animations." );
                }

                addFrames();
                info.animationFrames[Anim::IDLE1 + info.idleAnimationCount] = values;
                info.idlePriority.push_back( idlePriority );
                ++info.idleAnimationCount;
            }
            else if ( const auto iter = sequenceNames.find( key ); iter != sequenceNames.end() ) {
                addFrames();
                info.animationFrames[iter->second] = values;
            }
            else if ( key == "battle_foot" ) {
                requireCount( 2 );
                definition.battleFoot = { values[0], values[1] };
            }
            else if ( key == "map_foot" ) {
                requireCount( 2 );
                definition.mapFoot = { values[0], values[1] };
            }
            else if ( key == "portrait_foot" ) {
                requireCount( 2 );
                definition.portraitFoot = { values[0], values[1] };
            }
            else if ( key == "eye" ) {
                requireCount( 2 );
                info.eyePosition = { values[0], values[1] };
            }
            else if ( key == "troop_count_offset" ) {
                requireCount( 2 );
                info.troopCountOffsetLeft = values[0];
                info.troopCountOffsetRight = values[1];
            }
            else if ( key == "move_speed" || key == "idle_delay" ) {
                requireCount( 1 );
                if ( values[0] <= 0 ) {
                    reportError( location + "'" + key + "' must be positive." );
                }

                ( key == "move_speed" ? info.moveSpeed : info.idleAnimationDelay ) = static_cast<uint32_t>( values[0] );
            }
            else {
                reportError( location + "unknown key '" + key + "'." );
            }
        }

        for ( const char * key : { "battle_foot", "map_foot", "portrait_foot" } ) {
            if ( usedKeys.count( key ) == 0 ) {
                reportError( "'" + fileName + "': '" + key + "' is not defined." );
            }
        }

        if ( info.idleAnimationCount > 0 && usedKeys.count( "idle_delay" ) == 0 ) {
            reportError( "'" + fileName + "': 'idle_delay' is required for idle animations." );
        }

        if ( !info.isValid() ) {
            reportError( "'" + fileName + "': static, move, death, wince, attack_top, attack_front and attack_bottom are required." );
        }

        return definition;
    }

    // Walking images are drawn at the same position. The battlefield expects walking images to move forward
    // within a cell, so shifted copies of the images are made here.
    void shiftMoveImages( std::vector<fheroes2::Sprite> & images, Bin_Info::MonsterAnimInfo & info )
    {
        std::vector<int> & frames = info.animationFrames[Bin_Info::MonsterAnimInfo::MOVE_MAIN];
        std::vector<int> & offsets = info.frameXOffset[Bin_Info::MonsterAnimInfo::MOVE_MAIN];

        const int32_t frameCount = static_cast<int32_t>( frames.size() );

        for ( int32_t i = 0; i < frameCount; ++i ) {
            const int32_t shift = i * Battle::Cell::widthPx / frameCount;

            fheroes2::Sprite image = images[frames[i]];
            image.setPosition( image.x() + shift, image.y() );

            frames[i] = static_cast<int>( images.size() );
            offsets.push_back( shift );
            images.push_back( std::move( image ) );
        }
    }

    MonsterAssets loadMonsterAssets( fheroes2::H2DReader & reader, const std::string & prefix )
    {
        const std::string definitionFileName = prefix + "_anim.txt";
        const std::vector<uint8_t> definitionData = reader.getFile( definitionFileName );
        if ( definitionData.empty() ) {
            reportError( "'" + definitionFileName + "' is missing." );
        }

        AnimDefinition definition = parseAnimDefinition( { definitionData.begin(), definitionData.end() }, definitionFileName );

        MonsterAssets assets;

        for ( size_t i = 0; i < definition.battleImageCount; ++i ) {
            fheroes2::Sprite image = readImage( reader, getFrameFileName( prefix + "_battle", i ) );
            image.setPosition( -definition.battleFoot.x, -definition.battleFoot.y );
            assets.battleImages.push_back( std::move( image ) );
        }

        for ( size_t i = 0; i < mapFrameCount; ++i ) {
            fheroes2::Sprite image = readImage( reader, getFrameFileName( prefix + "_map", i ) );
            image.setPosition( mapFootPosition.x - definition.mapFoot.x, mapFootPosition.y - definition.mapFoot.y );
            assets.mapImages.push_back( std::move( image ) );
        }

        assets.armyIcon = readImage( reader, prefix + "_icon.image" );
        assets.armyIcon.setPosition( 0, 0 );

        assets.portrait = readImage( reader, prefix + "_portrait.image" );
        assets.portrait.setPosition( portraitFootPosition.x - definition.portraitFoot.x, portraitFootPosition.y - definition.portraitFoot.y );

        assets.animInfo = std::move( definition.info );
        shiftMoveImages( assets.battleImages, assets.animInfo );

        return assets;
    }

    bool getH2DFilePath( std::string & path )
    {
#if defined( MACOS_APP_BUNDLE )
        return Settings::findFile( "h2d", h2dFileName, path );
#else
        return Settings::findFile( System::concatPath( "files", "data" ), h2dFileName, path );
#endif
    }

    const MonsterAssets * getAssets( const int monsterId )
    {
        const auto iter = loadedAssets.find( monsterId );
        return iter == loadedAssets.end() ? nullptr : &iter->second;
    }
}

namespace fheroes2::ExtensionMonsters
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

        for ( const auto & [monsterId, prefix] : extensionMonsters ) {
            loadedAssets[monsterId] = loadMonsterAssets( reader, prefix );
        }
    }

    bool isExtensionMonster( const int monsterId )
    {
        return extensionMonsters.count( monsterId ) > 0;
    }

    Bin_Info::MonsterAnimInfo getAnimInfo( const int monsterId )
    {
        const MonsterAssets * assets = getAssets( monsterId );
        return assets ? assets->animInfo : Bin_Info::MonsterAnimInfo{};
    }

    std::vector<Sprite> getBattleImages( const int monsterId )
    {
        const MonsterAssets * assets = getAssets( monsterId );
        return assets ? assets->battleImages : std::vector<Sprite>{};
    }

    std::vector<Sprite> getPortraitImages( const int monsterId )
    {
        const MonsterAssets * assets = getAssets( monsterId );
        return assets ? std::vector<Sprite>{ assets->portrait } : std::vector<Sprite>{};
    }

    void addAdventureMapImages( std::vector<Sprite> & images )
    {
        for ( const auto & [monsterId, assets] : loadedAssets ) {
            // Monster images are located in the order of monster IDs starting from the first monster.
            const size_t firstFrame = static_cast<size_t>( monsterId - 1 ) * mapFrameCount;
            if ( images.size() < firstFrame + mapFrameCount ) {
                images.resize( firstFrame + mapFrameCount );
            }

            std::copy( assets.mapImages.begin(), assets.mapImages.end(), images.begin() + static_cast<std::ptrdiff_t>( firstFrame ) );
        }
    }

    void addArmyIcons( std::vector<Sprite> & images )
    {
        for ( const auto & [monsterId, assets] : loadedAssets ) {
            // The original resources have an image, which the engine doesn't use, in the slot of the first extension monster.
            const size_t index = static_cast<size_t>( monsterId - 1 );
            if ( images.size() <= index ) {
                images.resize( index + 1 );
            }

            images[index] = assets.armyIcon;
        }
    }
}

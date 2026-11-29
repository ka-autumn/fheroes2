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

#include "game_extension_monster_test.h"

#include <cstddef>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "army_troop.h"
#include "battle_animation.h"
#include "bin_info.h"
#include "extension_monsters.h"
#include "icn.h"
#include "image.h"
#include "map_object_info.h"
#include "monster.h"
#include "monster_anim.h"
#include "monster_info.h"
#include "mp2.h"
#include "race.h"
#include "serialize.h"
#include "speed.h"

namespace
{
    void require( const bool condition, const char * failure )
    {
        if ( !condition ) {
            throw std::runtime_error( failure );
        }
    }

    void verifyDefinition()
    {
        require( Monster::SAMURAI == 72, "The ID of the Samurai changed" );

        const Monster samurai{ Monster::SAMURAI };
        require( samurai.isValid() && !samurai.isRandomMonster(), "The Samurai must be a valid monster" );
        require( std::strcmp( samurai.GetName(), "Samurai" ) == 0, "Wrong name of the Samurai" );
        require( samurai.GetRace() == Race::SHOGUN, "The Samurai must belong to the Shogun race" );
        require( samurai.GetSpeed() == Speed::FAST, "Wrong speed of the Samurai" );
        require( samurai.isAbilityPresent( fheroes2::MonsterAbilityType::NO_ENEMY_RETALIATION ), "The Samurai must prevent retaliation" );
        require( samurai.GetRandomUnitLevel() == Monster::LevelType::LEVEL_3, "Wrong random monster level of the Samurai" );
        require( samurai.GetMonsterStrength() > 0, "The Samurai must have a positive strength" );
        require( samurai.ICNMonh() == ICN::MONH_SAMURAI, "Wrong portrait of the Samurai" );
        require( samurai.GetDwelling() == 0, "The Samurai must not belong to any dwelling" );

        for ( int i = 0; i < 1000; ++i ) {
            require( Monster::Rand( Monster::LevelType::LEVEL_ANY ).GetID() != Monster::SAMURAI
                         && Monster::Rand( Monster::LevelType::LEVEL_3 ).GetID() != Monster::SAMURAI,
                     "The Samurai leaked into random monsters" );
        }

        // Values for a comparison of strength during balancing.
        for ( const int id : { Monster::VETERAN_PIKEMAN, Monster::SWORDSMAN, Monster::MASTER_SWORDSMAN, Monster::WOLF, Monster::GRIFFIN, Monster::SAMURAI } ) {
            std::cout << Monster{ id }.GetName() << " strength: " << Monster{ id }.GetMonsterStrength() << std::endl;
        }
    }

    void verifyMapObjects()
    {
        const auto & objects = Maps::getObjectsByGroup( Maps::ObjectGroup::MONSTERS );
        require( objects.size() == static_cast<size_t>( Monster::SAMURAI ), "Unexpected number of monster objects" );

        // The editor expects that the object index plus one is equal to the monster ID.
        for ( size_t i = 0; i < objects.size(); ++i ) {
            require( objects[i].metadata[0] == i + 1, "The index of a monster object doesn't correspond to the monster ID" );
        }
        require( objects.back().objectType == MP2::OBJ_MONSTER, "The Samurai must be an ordinary monster object" );
    }

    void verifySaving()
    {
        RWStreamBuf stream;
        stream << Troop{ Monster::SAMURAI, 7 };

        Troop loaded;
        stream >> loaded;
        require( loaded.GetID() == Monster::SAMURAI && loaded.GetCount() == 7, "A troop of Samurai is not restored from a stream" );
    }

    void verifyAssets()
    {
        const fheroes2::ExtensionMonsters::Initializer initializer;

        const Bin_Info::MonsterAnimInfo info = Bin_Info::GetMonsterInfo( Monster::SAMURAI );
        require( info.isValid(), "Invalid animation of the Samurai" );

        const std::vector<fheroes2::Sprite> battleImages = fheroes2::ExtensionMonsters::getBattleImages( Monster::SAMURAI );
        for ( const std::vector<int> & frames : info.animationFrames ) {
            for ( const int frameId : frames ) {
                require( frameId >= 0 && static_cast<size_t>( frameId ) < battleImages.size(), "An animation refers to a missing image" );
            }
        }

        const AnimationReference reference{ Monster::SAMURAI };
        for ( const int state : { Monster_Info::MOVE_START, Monster_Info::MOVING, Monster_Info::MOVE_END, Monster_Info::MOVE_QUICK } ) {
            const std::vector<int> & frames = reference.getAnimationVector( state );
            require( !frames.empty() && reference.getAnimationOffset( state ).size() == frames.size(), "Wrong movement offsets" );
        }

        for ( const int state : { Monster_Info::STATIC, Monster_Info::IDLE, Monster_Info::MELEE_TOP, Monster_Info::MELEE_FRONT, Monster_Info::MELEE_BOT,
                                  Monster_Info::WNCE, Monster_Info::WNCE_UP, Monster_Info::KILL } ) {
            require( !reference.getAnimationVector( state ).empty(), "A required animation is empty" );
        }

        require( fheroes2::ExtensionMonsters::getPortraitImages( Monster::SAMURAI ).size() == 1, "Missing portrait" );

        // The original resources have 9 map images for each of 66 monsters and 72 army icons.
        std::vector<fheroes2::Sprite> mapImages( 594 );
        fheroes2::ExtensionMonsters::addAdventureMapImages( mapImages );
        require( mapImages.size() == static_cast<size_t>( Monster::SAMURAI ) * 9 && !mapImages.back().empty() && mapImages[593].empty(), "Wrong location of map images" );

        std::vector<fheroes2::Sprite> icons( 72 );
        fheroes2::ExtensionMonsters::addArmyIcons( icons );
        require( icons.size() == 72 && !icons.back().empty() && icons[70].empty(), "Wrong location of the army icon" );
    }
}

namespace Game
{
    void verifyExtensionMonsters()
    {
        verifyDefinition();
        verifyMapObjects();
        verifySaving();
        verifyAssets();
        std::cout << "Extension monster tests passed" << std::endl;
    }
}

#endif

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

#include "game_shogun_test.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

#include "buildinginfo.h"
#include "castle.h"
#include "castle_building_info.h"
#include "game.h"
#include "game_auto_playtest.h"
#include "game_io.h"
#include "game_over.h"
#include "game_static.h"
#include "heroes.h"
#include "icn.h"
#include "kingdom.h"
#include "maps_fileinfo.h"
#include "monster.h"
#include "mus.h"
#include "players.h"
#include "race.h"
#include "resource.h"
#include "serialize.h"
#include "settings.h"
#include "skill.h"
#include "skill_static.h"
#include "ui_language.h"
#include "world.h"

namespace
{
    void require( const bool condition, const char * failure )
    {
        if ( !condition ) {
            throw std::runtime_error( failure );
        }
    }

    void verifyRaceSelection()
    {
        require( std::strcmp( Race::String( Race::SHOGUN ), "Shogun" ) == 0, "Missing Shogun race name" );
        require( std::strcmp( Race::DoubleLinedString( Race::SHOGUN ), Race::String( Race::SHOGUN ) ) == 0, "Missing Shogun name in the six-player layout" );
        require( !Race::isEvilRace( Race::SHOGUN ) && !Race::isMagicalRace( Race::SHOGUN ), "Shogun must be good and non-magical" );
        require( Race::getNextRace( Race::NECR, true ) == Race::SHOGUN && Race::getNextRace( Race::SHOGUN, true ) == Race::RAND,
                 "Shogun missing in forward MP2 selection" );
        require( Race::getPreviousRace( Race::RAND, true ) == Race::SHOGUN && Race::getPreviousRace( Race::SHOGUN, true ) == Race::NECR,
                 "Shogun missing in backward MP2 selection" );
        require( Race::getNextRace( Race::NECR ) == Race::RAND && Race::getPreviousRace( Race::RAND ) == Race::NECR, "The editor or native map race selection changed" );
        for ( int index = 0; index <= 7; ++index ) {
            // The result is widened first: comparing the narrow return type with Shogun directly is always true,
            // which Clang rejects, and the check would silently stop working if the return type became wider.
            const int race = Race::IndexToRace( index );
            require( race != Race::SHOGUN, "Shogun leaked into map race indices" );
        }
        for ( int draw = 0; draw < 100; ++draw ) {
            require( Race::Rand() != Race::SHOGUN, "Shogun leaked into random races" );
        }
    }

    void verifyKnightDelegation()
    {
        const Skill::FactionProperties * knightProperties = GameStatic::GetFactionProperties( Race::KNGT );
        const Skill::FactionProperties * shogunProperties = GameStatic::GetFactionProperties( Race::SHOGUN );
        require( knightProperties && shogunProperties && shogunProperties != knightProperties, "Missing Shogun faction properties" );
        require( knightProperties->heroInitialPrimarySkills.attack == 2 && knightProperties->weightsOfPrimarySkillsForLowLevels.defense == 45,
                 "The Knight faction properties changed" );
        require( shogunProperties->heroInitialPrimarySkills.attack == 3 && shogunProperties->heroInitialPrimarySkills.defense == 1
                     && shogunProperties->heroInitialPrimarySkills.power == 1 && shogunProperties->heroInitialPrimarySkills.knowledge == 1,
                 "Wrong initial primary skills of the Shogun heroes" );
        require( shogunProperties->weightsOfPrimarySkillsForLowLevels.attack == 45 && shogunProperties->weightsOfPrimarySkillsForLowLevels.defense == 30
                     && shogunProperties->weightsOfPrimarySkillsForLowLevels.power == 15 && shogunProperties->weightsOfPrimarySkillsForLowLevels.knowledge == 10
                     && shogunProperties->weightsOfPrimarySkillsForHighLevels.attack == 30 && shogunProperties->weightsOfPrimarySkillsForHighLevels.defense == 25
                     && shogunProperties->weightsOfPrimarySkillsForHighLevels.power == 25 && shogunProperties->weightsOfPrimarySkillsForHighLevels.knowledge == 20
                     && shogunProperties->boundaryBetweenLowAndHighLevels == 10,
                 "Wrong primary skill growth of the Shogun heroes" );
        require( shogunProperties->heroInitialSecondarySkills.archery == Skill::Level::BASIC
                     && shogunProperties->heroInitialSecondarySkills.leadership == Skill::Level::BASIC && shogunProperties->heroInitialSecondarySkills.ballistics == 0,
                 "Wrong initial secondary skills of the Shogun heroes" );
        require( MUS::FromRace( Race::SHOGUN ) == MUS::FromRace( Race::KNGT ), "Missing Shogun castle music" );
        require( Race::getRaceIcnIndex( Race::SHOGUN, false ) == Race::getRaceIcnIndex( Race::KNGT, false )
                     && Race::getRaceIcnIndex( Race::SHOGUN, true ) == Race::getRaceIcnIndex( Race::KNGT, true ),
                 "Missing Shogun race icon" );
        require( ICN::getCaptainIcnId( Race::SHOGUN ) == ICN::getCaptainIcnId( Race::KNGT )
                     && ICN::getBuildingIcnId( Race::SHOGUN ) == ICN::getBuildingIcnId( Race::KNGT )
                     && ICN::getCastleIcnId( Race::SHOGUN ) == ICN::getCastleIcnId( Race::KNGT ),
                 "Missing Shogun castle interface art" );
        const auto knightDrawingOrder = fheroes2::getBuildingDrawingPriorities( Race::KNGT, GameVersion::SUCCESSION_WARS );
        require( !knightDrawingOrder.empty() && fheroes2::getBuildingDrawingPriorities( Race::SHOGUN, GameVersion::SUCCESSION_WARS ) == knightDrawingOrder,
                 "Missing Shogun castle drawing order" );

        for ( const BuildingType building : { BUILD_TAVERN, BUILD_MAGEGUILD1, BUILD_SPEC, DWELLING_MONSTER1, DWELLING_UPGRADE6 } ) {
            const char * shogunBuilding = fheroes2::getBuildingName( Race::SHOGUN, building );
            const char * knightBuilding = fheroes2::getBuildingName( Race::KNGT, building );
            require( shogunBuilding && knightBuilding && std::strcmp( shogunBuilding, knightBuilding ) == 0, "Missing Shogun building name" );
            require( Castle::GetICNBuilding( building, Race::SHOGUN ) == Castle::GetICNBuilding( building, Race::KNGT ), "Missing Shogun building art" );
            require( BuildingInfo::GetCost( building, Race::SHOGUN ) == BuildingInfo::GetCost( building, Race::KNGT ), "Wrong Shogun building cost" );
            require( fheroes2::getBuildingRequirement( Race::SHOGUN, building ) == fheroes2::getBuildingRequirement( Race::KNGT, building ),
                     "Wrong Shogun building requirement" );
        }

        const Castle shogunCastle( 0, 0, Race::SHOGUN );
        for ( const BuildingType dwelling : { DWELLING_MONSTER1, DWELLING_MONSTER2, DWELLING_MONSTER3, DWELLING_MONSTER4, DWELLING_MONSTER5, DWELLING_MONSTER6,
                                              DWELLING_UPGRADE2, DWELLING_UPGRADE3, DWELLING_UPGRADE4, DWELLING_UPGRADE5, DWELLING_UPGRADE6 } ) {
            const Monster shogunUnit( Race::SHOGUN, dwelling );
            require( shogunUnit.isValid() && shogunUnit == Monster( Race::KNGT, dwelling ), "Missing Knight unit in Shogun dwelling" );
            require( shogunCastle.isNativeMonster( shogunUnit ), "Knight unit treated as foreign in Shogun castle" );
        }
        require( !shogunCastle.isNativeMonster( Monster( Race::BARB, DWELLING_MONSTER1 ) ), "Foreign unit treated as native in Shogun castle" );
    }

    void verifySaveRoundTrip()
    {
        constexpr std::array<int, 7> races{ Race::KNGT, Race::BARB, Race::SORC, Race::WRLK, Race::WZRD, Race::NECR, Race::SHOGUN };
        for ( const int race : races ) {
            Player player( PlayerColor::BLUE );
            player.SetRace( race );
            const Castle castle( 0, 0, race );

            RWStreamBuf save;
            save << player << castle;
            save.seek( 0 );

            Player loadedPlayer;
            Castle loadedCastle;
            save >> loadedPlayer >> loadedCastle;
            require( !save.fail() && loadedPlayer.GetRace() == race && loadedCastle.GetRace() == race, "Player or castle race was lost in the save stream" );
        }
    }

    // The pool of the heroes for hire must remain exactly the same as in the original game unless there is a Shogun player in the game.
    void verifyHeroesForHire( const std::function<Heroes *( int )> & getHeroForHire, const bool isShogunInGame )
    {
        for ( const int race : { Race::NONE, Race::KNGT, Race::BARB, Race::SORC, Race::WRLK, Race::WZRD, Race::NECR } ) {
            for ( int draw = 0; draw < 200; ++draw ) {
                const Heroes * hero = getHeroForHire( race );
                require( hero != nullptr && ( hero->GetID() <= Heroes::CELIA || Heroes::isShogunHeroId( hero->GetID() ) ),
                         "A hero outside of the regular heroes was offered" );
                require( isShogunInGame || !Heroes::isShogunHeroId( hero->GetID() ), "A Shogun hero was offered in a game without Shogun players" );
                require( race == Race::NONE || hero->GetRace() == race || hero->GetRace() == Race::NONE, "A hero of another race was offered" );
            }
        }

        // The castle of the Shogun always offers the Shogun heroes.
        for ( int draw = 0; draw < 200; ++draw ) {
            const Heroes * hero = getHeroForHire( Race::SHOGUN );
            require( hero != nullptr && hero->GetRace() == Race::SHOGUN && Heroes::isShogunHeroId( hero->GetID() ), "The Shogun castle did not offer a Shogun hero" );
        }
    }

    void verifyHeroesForHire( const bool isShogunInGame )
    {
        verifyHeroesForHire( []( const int race ) { return world.GetHeroForHire( race ); }, isShogunInGame );
    }

    // The checks of the Shogun heroes which don't require the data of the original game.
    void verifyShogunHeroes()
    {
        AllHeroes heroes;
        heroes.Init();

        const std::array<std::string, 4> names{ "Genjuro", "Ryuzo", "Tomoe", "Shiranui" };
        for ( int heroId = Heroes::GENJURO; heroId <= Heroes::SHIRANUI; ++heroId ) {
            const Heroes * hero = heroes.Get( heroId );
            require( hero != nullptr && hero->GetRace() == Race::SHOGUN && hero->GetID() == heroId, "Wrong Shogun hero" );
            require( hero->GetName() == names[static_cast<size_t>( heroId - Heroes::GENJURO )], "Wrong name of a Shogun hero" );
            require( ICN::getHeroPortraitIcnId( heroId ) != ICN::UNKNOWN, "Missing portrait of a Shogun hero" );
        }

        // The pool of the heroes for hire depends on the races of the players, including the ones who have been defeated.
        const auto hire = [&heroes]( const int race ) { return heroes.GetHeroForHire( race, Heroes::UNKNOWN ); };

        Players & players = Settings::Get().GetPlayers();
        players.Init( PlayerColor::BLUE | PlayerColor::RED );
        for ( Player * player : players ) {
            player->SetRace( Race::KNGT );
        }
        verifyHeroesForHire( hire, false );

        players.front()->SetRace( Race::SHOGUN );
        verifyHeroesForHire( hire, true );

        Players::SetPlayerInGame( players.front()->GetColor(), false );
        verifyHeroesForHire( hire, true );
        players.clear();

        // All the heroes survive saving and loading.
        {
            RWStreamBuf stream;
            stream << heroes;
            stream.seek( 0 );

            AllHeroes loadedHeroes;
            stream >> loadedHeroes;
            require( !stream.fail(), "The heroes were not loaded" );
            require( loadedHeroes.Get( Heroes::SHIRANUI ) != nullptr, "The Shogun heroes were lost in the save stream" );
        }

        // A save with an unexpected number of heroes cannot be used, because the IDs of the heroes in it don't correspond to the IDs of this version.
        {
            RWStreamBuf stream;
            stream.setBigendian( true );
            stream.put32( static_cast<uint32_t>( Heroes::GENJURO + 1 ) );
            for ( const Heroes * hero : heroes ) {
                if ( hero->GetID() > Heroes::GENJURO ) {
                    break;
                }

                stream << *hero;
            }

            AllHeroes loadedHeroes;
            stream >> loadedHeroes;
            require( stream.fail(), "A save with an unexpected number of heroes was loaded" );
        }
    }

    // Saves made before the Shogun heroes were introduced do not contain them.
    void verifyLoadingOfSaveWithoutShogunHeroes()
    {
        AllHeroes heroes;
        heroes.Init();

        RWStreamBuf stream;
        stream.setBigendian( true );
        stream.put32( static_cast<uint32_t>( Heroes::GENJURO ) );
        for ( const Heroes * hero : heroes ) {
            if ( hero->GetID() >= Heroes::GENJURO ) {
                break;
            }

            stream << *hero;
        }

        AllHeroes loadedHeroes;
        stream >> loadedHeroes;
        require( !stream.fail(), "The save without the Shogun heroes did not load" );

        for ( int heroId = Heroes::GENJURO; heroId <= Heroes::SHIRANUI; ++heroId ) {
            const Heroes * hero = loadedHeroes.Get( heroId );
            require( hero != nullptr && hero->GetRace() == Race::SHOGUN && hero->GetID() == heroId, "The Shogun heroes were not added to the old save" );
        }
        require( loadedHeroes.Get( Heroes::LORDKILBURN ) != nullptr && loadedHeroes.Get( Heroes::CELIA ) != nullptr,
                 "The original heroes disappeared from the old save" );
    }

    PlayerColor startShogunMap( const char * mapPath, const bool allSelectablePlayers )
    {
        Maps::FileInfo map;
        require( map.readMP2Map( mapPath, false ), "Unable to read the MP2 test map" );

        Settings & settings = Settings::Get();
        settings.SetGameType( Game::TYPE_STANDARD );
        settings.setCurrentMapInfo( map );
        Players & players = settings.GetPlayers();
        players.Init( map );

        PlayerColor firstShogun = PlayerColor::NONE;
        for ( Player * player : players ) {
            if ( map.AllowChangeRace( player->GetColor() ) ) {
                player->SetRace( Race::SHOGUN );
                if ( firstShogun == PlayerColor::NONE ) {
                    firstShogun = player->GetColor();
                }
                if ( !allSelectablePlayers ) {
                    break;
                }
            }
        }
        require( firstShogun != PlayerColor::NONE, "The test map needs a player with selectable race" );
        players.SetStartGame();
        require( world.LoadMapMP2( mapPath, map.version == GameVersion::SUCCESSION_WARS ), "Unable to start the MP2 test map" );

        // The heroes who are placed on the map for a Shogun player must be the Shogun heroes.
        size_t initialShogunHeroes = 0;
        for ( const Player * player : players ) {
            if ( player->GetRace() != Race::SHOGUN ) {
                continue;
            }

            for ( const Heroes * hero : world.GetKingdom( player->GetColor() ).GetHeroes() ) {
                // The map may specify the race of a hero explicitly. Such a hero keeps its race, only the heroes of the random race become the Shogun heroes.
                std::cout << "Hero " << hero->GetID() << " race=" << hero->GetRace() << '\n';
                if ( hero->GetRace() == Race::SHOGUN ) {
                    require( Heroes::isShogunHeroId( hero->GetID() ), "A Shogun hero has the ID of another hero" );
                    ++initialShogunHeroes;
                }
            }
        }
        std::cout << "Shogun heroes placed by the map: " << initialShogunHeroes << '\n';

        return firstShogun;
    }
}

void Game::verifyShogunRace()
{
    verifyRaceSelection();
    verifyKnightDelegation();
    verifySaveRoundTrip();
    verifyShogunHeroes();
    verifyLoadingOfSaveWithoutShogunHeroes();
}

void Game::verifyShogunMap( const char * mapPath, const char * savePath )
{
    const PlayerColor shogunColor = startShogunMap( mapPath, false );
    Kingdom & kingdom = world.GetKingdom( shogunColor );
    const VecCastles & castles = kingdom.GetCastles();
    const auto castleIt
        = std::find_if( castles.begin(), castles.end(), []( const Castle * castle ) { return castle->GetRace() == Race::SHOGUN && castle->AllowBuyHero(); } );
    require( kingdom.GetRace() == Race::SHOGUN && castleIt != castles.end(), "The test map needs a Shogun castle with room to recruit" );
    Castle & castle = **castleIt;
    const int32_t castleIndex = castle.GetIndex();

    verifyHeroesForHire( true );

    Heroes * hero = castle.RecruitHero( world.GetHeroForHire( Race::SHOGUN ) );
    require( hero && hero->GetRace() == Race::SHOGUN && hero->GetColor() == shogunColor && Heroes::isShogunHeroId( hero->GetID() ),
             "The Shogun castle could not recruit a Shogun hero" );
    require( hero->GetAttack() == 3 && hero->GetDefense() == 1 && hero->GetPower() == 1 && hero->GetKnowledge() == 1,
             "Wrong primary skills of the recruited Shogun hero" );
    require( hero->GetLevelSkill( Skill::Secondary::ARCHERY ) == Skill::Level::BASIC && hero->GetLevelSkill( Skill::Secondary::LEADERSHIP ) == Skill::Level::BASIC
                 && hero->GetLevelSkill( Skill::Secondary::BALLISTICS ) == Skill::Level::NONE,
             "Wrong secondary skills of the recruited Shogun hero" );
    require( hero->GetArmy().GetOccupiedSlotCount() > 0 && hero->GetArmy().GetTroop( 0 )->GetID() == Monster( Race::SHOGUN, DWELLING_MONSTER1 ).GetID(),
             "Wrong starting army of the recruited Shogun hero" );
    const int heroId = hero->GetID();
    const int32_t heroIndex = hero->GetIndex();
    const std::string heroName = hero->GetName();
    const int32_t heroAttack = hero->GetAttack();
    const size_t heroArmySize = hero->GetArmy().GetOccupiedSlotCount();

    require( Save( savePath ), "The Shogun game did not save" );
    require( Load( savePath ) == fheroes2::GameMode::START_GAME, "The Shogun save did not load" );

    const Kingdom & loadedKingdom = world.GetKingdom( shogunColor );
    const VecCastles & loadedCastles = loadedKingdom.GetCastles();
    require( loadedKingdom.GetRace() == Race::SHOGUN
                 && std::any_of( loadedCastles.begin(), loadedCastles.end(),
                                 [castleIndex]( const Castle * loadedCastle ) {
                                     return loadedCastle->GetIndex() == castleIndex && loadedCastle->GetRace() == Race::SHOGUN;
                                 } ),
             "The Shogun castle or player did not survive save and load" );
    const Heroes * loadedHero = world.GetHeroes( heroId );
    require( loadedHero && loadedHero->GetColor() == shogunColor && loadedHero->GetRace() == Race::SHOGUN && loadedHero->GetIndex() == heroIndex
                 && loadedHero->GetName() == heroName && loadedHero->GetAttack() == heroAttack && loadedHero->GetArmy().GetOccupiedSlotCount() == heroArmySize
                 && loadedHero->GetLevelSkill( Skill::Secondary::ARCHERY ) == Skill::Level::BASIC
                 && loadedHero->GetLevelSkill( Skill::Secondary::LEADERSHIP ) == Skill::Level::BASIC,
             "The recruited Shogun hero did not survive save and load" );
}

void Game::verifyShogunPlaythrough( const char * mapPath )
{
    startShogunMap( mapPath, true );

    // The map places all four Shogun heroes. Dismiss them, so that the Shogun players have to recruit the Shogun heroes by themselves.
    for ( const Player * player : Settings::Get().GetPlayers() ) {
        if ( player->GetRace() == Race::SHOGUN ) {
            const VecHeroes heroes = world.GetKingdom( player->GetColor() ).GetHeroes();
            for ( Heroes * hero : heroes ) {
                hero->Dismiss( 0 );
                require( hero->isAvailableForHire(), "The Shogun hero was not dismissed" );
            }
        }
    }

    Settings & settings = Settings::Get();
    settings.SetGameType( TYPE_AUTO_PLAYTEST );
    settings.SetAIMoveSpeed( 0 );

    auto & playtest = fheroes2::AutoPlaytest::instance();
    playtest.reset( settings.GetPlayers().GetColors() );
    playtest.enableAnimation( false );
    playtest.enableSounds( false );

    require( StartGame() == fheroes2::GameMode::HIGHSCORES_STANDARD, "The AI playthrough did not reach a victory" );

    bool shogunWon = false;
    bool shogunLost = false;
    for ( const auto & playerResult : playtest.getResults().back() ) {
        const Player * player = Players::Get( playerResult.color );
        if ( player && player->GetRace() == Race::SHOGUN ) {
            if ( playerResult.state == fheroes2::AutoPlaytest::PlayerState::WINNER ) {
                shogunWon |= world.CheckKingdomWins( world.GetKingdom( playerResult.color ) ) != GameOver::COND_NONE;
            }
            else if ( playerResult.state == fheroes2::AutoPlaytest::PlayerState::LOSER ) {
                shogunLost = true;
            }
        }
    }
    require( shogunWon && shogunLost, "The playthrough needs a Shogun winner and a Shogun loser" );

    // All the initial heroes were dismissed and the heroes of the defeated players are dismissed as well, so a Shogun hero serving a kingdom has been recruited by the
    // AI. The AI may prefer the hero of the second slot of the tavern, which can be a hero of another race, so the number of the Shogun heroes is only reported.
    size_t recruitedHeroes = 0;
    size_t recruitedShogunHeroes = 0;
    for ( const Player * player : Settings::Get().GetPlayers() ) {
        if ( player->GetRace() == Race::SHOGUN ) {
            for ( const Heroes * hero : world.GetKingdom( player->GetColor() ).GetHeroes() ) {
                ++recruitedHeroes;
                recruitedShogunHeroes += Heroes::isShogunHeroId( hero->GetID() ) ? 1 : 0;
            }
        }
    }
    require( recruitedHeroes > 0, "The Shogun players did not recruit any hero during the playthrough" );
    std::cout << "Heroes recruited by the Shogun players: " << recruitedHeroes << ", the Shogun heroes among them: " << recruitedShogunHeroes << '\n';
    std::cout << "Shogun victory and defeat confirmed by AI playthrough on day " << world.CountDay() << '\n';
}

void Game::verifyShogunRegression( const char * mp2Path, const char * nativeMapPath, const char * savePath )
{
    Settings & settings = Settings::Get();
    settings.SetGameType( TYPE_STANDARD );
    Players & players = settings.GetPlayers();

    const auto verifyOriginalRaces = [&players]() {
        require( players.size() > 0 && std::none_of( players.begin(), players.end(), []( const Player * player ) { return ( player->GetRace() & Race::SHOGUN ) != 0; } ),
                 "Shogun leaked into an original game" );
    };

    Maps::FileInfo map;
    require( map.readMP2Map( mp2Path, false ), "Unable to read the original MP2 map" );
    settings.setCurrentMapInfo( map );
    players.Init( map );
    players.SetStartGame();
    require( world.LoadMapMP2( mp2Path, map.version == GameVersion::SUCCESSION_WARS ), "Unable to start the original MP2 map" );
    verifyOriginalRaces();
    verifyHeroesForHire( false );

    require( map.readResurrectionMap( nativeMapPath, false, fheroes2::getCurrentLanguage() ), "Unable to read the existing .fh2m map" );
    settings.setCurrentMapInfo( map );
    players.Init( map );
    players.SetStartGame();
    require( world.loadResurrectionMap( nativeMapPath ), "Unable to start the existing .fh2m map" );
    verifyOriginalRaces();
    verifyHeroesForHire( false );

    require( Load( savePath ) == fheroes2::GameMode::START_GAME, "Unable to load the existing save" );
    verifyOriginalRaces();
    verifyHeroesForHire( false );
}
#endif

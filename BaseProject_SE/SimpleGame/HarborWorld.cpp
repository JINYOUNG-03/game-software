#include "stdafx.h"
#include "HarborWorld.h"
#include "Profiler.h"
#include "CharacterPresentation.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iterator>
#include <limits>
#include <locale>
#include <sstream>
#include <map>

namespace Harbor
{
    namespace
    {
        float Distance(const Level::Position& a, const Level::Position& b)
        {
            return std::hypot(a.x - b.x, a.y - b.y);
        }

        bool IsCombatAction(Action action)
        {
            return action == Action::Hunt || action == Action::Raid || action == Action::Defend;
        }

        bool IsMerchant(const Npc& npc)
        {
            return npc.job == Job::Merchant || npc.job == Job::Broker;
        }

        int Bounded(int value, int minimum, int maximum)
        {
            return (std::max)(minimum, (std::min)(maximum, value));
        }

        constexpr int HideOrder = 4;
        constexpr int HidePayPerPiece = 6;
        constexpr int OpeningHuntSite = 9;
        constexpr float OpeningHuntRadius = 15.0f;

        struct LedgerAccount
        {
            int person;
            const wchar_t* name;
            const wchar_t* title;
            const wchar_t* opening;
            const wchar_t* context;
            const wchar_t* question;
            const wchar_t* answer;
            const wchar_t* journal;
            const wchar_t* note;
        };

        constexpr LedgerAccount
            LedgerAccounts
                [] =
                    {
                        {
                            1,
                            L"\ub3c4\uc724",
                            L"\uc0ac\ub77c\uc9c4 \ub3d9\uc0dd",
                            L"\uc5ec\uae30 \ubd10. '\ub3c4\ud558, \uc57d \ub450 \ucca9, \ubcf4\uc99d\uc778 \uc625\ubd84.' \ub3c4\ud558\ub294 \ub0b4 \ub3d9\uc0dd\uc774\uc57c. \uc5f4\ub450 \ud574 \uc804 \uc57d\uc744 \ub098\ub974\ub7ec \ub098\uac04 \ub4a4\ub85c \ub3cc\uc544\uc624\uc9c0 \uc54a\uc558\uc5b4.",
                            L"\uad00\uccad\uc5d0\uc120 \ubc30\uac00 \uac00\ub77c\uc549\uc558\ub2e4\uace0 \ud588\ub294\ub370 \uc2dc\uc2e0\ub3c4 \uc720\ud488\ub3c4 \uc5c6\uc5c8\uc5b4. \uc774 \ud55c \uc904\uc774\ub77c\ub3c4 \uc7a5\ud130\uc5d0 \uac78\uba74, \uadf8\ub0a0 \ub3c4\ud558\ub97c \ubcf8 \uc0ac\ub78c\uc774 \ub098\uc124\uc9c0 \ubab0\ub77c.",
                            L"\uadf8\ub0a0 \ubcf8 \uc0ac\ub78c\uc744 \ucc3e\uc73c\ub824\uba74 \uc774\ub984\uc774 \ud544\uc694\ud55c \uac70\uc57c?",
                            L"\uc751. \ubc30\uc5d0 \ud0d4\ub294\uc9c0, \uc911\uac04\uc5d0 \uc218\ub808\ub85c \uac08\uc544\ud0d4\ub294\uc9c0\ubd80\ud130 \uc54c\uace0 \uc2f6\uc5b4. \ub2e4\ub9cc \uc606\uc5d0 \uc801\ud78c \ubcf4\uc99d\uc778 \uc774\ub984\uae4c\uc9c0 \ub0b4\uac78\uba74 \uadf8 \uc9d1\uc5d0\ub3c4 \uc0ac\ub78c\uc774 \ucc3e\uc544\uac00\uaca0\uc9c0.",
                            L"\ub3c4\uc724 \u00b7 \ub3d9\uc0dd \ub3c4\ud558\ub97c \ubcf8 \uc0ac\ub78c\uc744 \ucc3e\uc73c\ub824\uba74 \uc774\ub984\uc744 \uc54c\ub824\uc57c \ud55c\ub2e4.",
                            L"\ub3d9\uc0dd \ub3c4\ud558\ub294 \uc57d\uc744 \ub098\ub974\ub7ec \ub098\uac14\ub2e4 \ub3cc\uc544\uc624\uc9c0 \uc54a\uc558\ub2e4. \uadf8\ub0a0 \ud568\uaed8 \ub098\uac14\ub358 \uc0ac\ub78c\uc774\ub77c\ub3c4 \ucc3e\uace0 \uc2f6\ub2e4.",
                        },
                        {
                            4,
                            L"\ud558\ub78c",
                            L"\ubcf4\uc99d\uc778\uc758 \uc774\ub984",
                            L"\uc625\ubd84\uc740 \uc6b0\ub9ac \uc5b4\uba38\ub2c8\uc57c. \uc0ac\ub78c\ub4e4\uc774 \uadf8 \uc774\ub984\uc744 \ubcf4\uace0 \uc57d\uc744 \ube7c\ub3cc\ub9b0 \uc0ac\ub78c\uc774\ub77c\uace0 \ud560\uae4c \ubd10 \uac81\ub098.",
                            L"\uadf8\ub54c \uad00\ubb38\uc774 \ub2eb\ud614\uc5b4. \uc57d\uc744 \uaebc\ub0b4 \uc8fc\ub824\uba74 \uac12\uc774 \ub5bc\uc774\uac70\ub098 \uc9d0\uc774 \uc5c6\uc5b4\uc9c8 \ub54c \ub300\uc2e0 \ucc45\uc784\uc9c8 \uc0ac\ub78c\uc774 \ud544\uc694\ud588\ub300. \uc5b4\uba38\ub2c8\ub294 \uc9d1\uc9d1\ub9c8\ub2e4 \uc553\ub294 \uc560\ub4e4\uc774 \uc788\uc5b4\uc11c \uc774\ub984\uc744 \uc368 \uc92c\uace0.",
                            L"\uadf8\ub7fc \uc774\ub984\uc774 \uc54c\ub824\uc9c0\uba74 \ub124 \uc5b4\uba38\ub2c8\ud55c\ud14c \ubb34\uc2a8 \uc77c\uc774 \uc0dd\uaca8?",
                            L"\uc9c0\ub09c\ub2ec\uc5d0\ub3c4 \ubc30 \uc598\uae30\uac00 \ub098\uc624\uc790 \uc774\uc6c3\uc774 \uc6b0\ub9ac \uc9d1\uc5d0 \uc640\uc11c \uc57d\uc744 \uc5b4\ub514 \uc228\uacbc\ub0d0\uace0 \ubb3c\uc5c8\uc5b4. \uc7a5\ubd80\uc5d0 \uc774\ub984\uae4c\uc9c0 \ubcf4\uc774\uba74 \uc774\ubc88\uc5d4 \uc5b4\uba38\ub2c8 \ub9d0\ubcf4\ub2e4 \uadf8 \uc885\uc774\ub97c \ubbff\uaca0\uc9c0.",
                            L"\ud558\ub78c \u00b7 \uc57d\uac12\uc744 \ubcf4\uc99d\ud55c \uc5b4\uba38\ub2c8 \uc625\ubd84\uc774 \uc57d\uc744 \ube7c\ub3cc\ub838\ub2e4\uace0 \ubab0\ub9b4 \uc218 \uc788\ub2e4.",
                            L"\uc5b4\uba38\ub2c8 \uc625\ubd84\uc740 \uac07\ud78c \uc9d1\uc5d0 \uc57d\uc744 \ubcf4\ub0b4\ub824\uace0 \ubcf4\uc99d\uc744 \uc130\ub2e4. \uc774\uc6c3\uc740 \ubc30 \uc774\uc57c\uae30\ub9cc \ub098\uc640\ub3c4 \uc6b0\ub9ac \uc9d1\uc774 \uc57d\uc744 \uc228\uacbc\ub2e4\uace0 \uc758\uc2ec\ud55c\ub2e4.",
                        },
                        {
                            2,
                            L"\uc138\ub77c\ud2b8",
                            L"\uad00\uccad\uc774 \ubd09\uc778\ud55c \uae30\ub85d",
                            L"\uc774\ub984 \uc606\uc5d0 \uc801\ud78c \uac74 \uc57d\uc744 \ub0b4\uc900 \uae30\ub85d\uc774\uc624. \uc57d\uc744 \ub204\uac00 \ubc1b\uc558\ub294\uc9c0, \uc5b4\ub514\uc11c \ube7c\ub3cc\ub838\ub294\uc9c0\uae4c\uc9c0 \uc774 \uc7a5\ubd80 \ud55c \uad8c\uc73c\ub85c \uc54c \uc218\ub294 \uc5c6\uc18c.",
                            L"\uadf8\ub54c \uc57d\uc744 \ub0b4\ubcf4\ub0b4\uc9c0 \ub9d0\ub77c\uace0 \ud55c \uac83\ub3c4 \uad00\uccad\uc774\uc624. \uc6b0\ub9ac \ucabd \ubb38\uc11c\uae4c\uc9c0 \ucc3d\uace0 \ucd9c\uc785\ubd80\uc640 \ub300\uc870\ud574\uc57c, \ub204\uac00 \ub9c9\uc558\uace0 \ub204\uac00 \uae38\uc744 \ub0b4\uc92c\ub294\uc9c0 \uc54c \uc218 \uc788\uc18c.",
                            L"\uad00\uccad\uc5d0 \ub9e1\uae30\uba74 \uac00\uc871\ub4e4\ub3c4 \uc870\uc0ac \uacb0\uacfc\ub97c \ub4e4\uc744 \uc218 \uc788\uc18c?",
                            L"\uc6d0\ubcf8\uacfc \ud604\uc7a5\ubd80\ud130 \uc9c0\ud0a4\uaca0\uc18c. \uc870\uc0ac\ud558\ub294 \ub3d9\uc548 \uac00\uc871\ub4e4\ub3c4 \ud604\uc7a5\uc5d0 \ubabb \ub4e4\uc5b4\uc624\uace0 \uae30\ub85d\uc744 \uc5b8\uc81c \ud480\uc9c0\ub3c4 \uc7a5\ub2f4 \ubabb \ud558\uc624. \uadf8 \uc870\uac74\uc73c\ub85c \uc6d0\ubcf8\uc744 \ub9e1\uae30\uba74 30\ub0e5\uc744 \ub4dc\ub9ac\uaca0\uc18c.",
                            L"\uc138\ub77c\ud2b8 \u00b7 \uad00\uccad\uc740 \uc6d0\ubcf8\uc744 \ub300\uc870\ud560 \uc218 \uc788\uc9c0\ub9cc \uac00\uc871\uc758 \uc811\uadfc\uacfc \uacf5\uac1c \uc2dc\uc810\uc744 \ud1b5\uc81c\ud55c\ub2e4.",
                            L"\uc7a5\ubd80\uc640 \ucc3d\uace0 \ucd9c\uc785\ubd80, \uad00\ubb38\uc758 \uae08\uc9c0 \uba85\ub839\uc744 \ub300\uc870\ud560 \uac83. \uc6d0\ubcf8\uc744 \uc811\uc218\ud558\uba74 \uc870\uc0ac \uae30\uac04\uc5d0\ub294 \ud604\uc7a5\uc744 \ud1b5\uc81c\ud55c\ub2e4.",
                        },
                        {
                            3,
                            L"\uc774\uc548",
                            L"\uc6d0\ubcf8\uc744 \uc0ac\ub824\ub294 \uc0ac\ub78c",
                            L"\ubd80\ub450\uc5d0 \uadf8\ub54c \uc57d\uc744 \ub314\ub358 \uc0c1\ud68c \uc0ac\ub78c\uc774 \uc640 \uc788\uc5b4. \uc790\uae30\ub124 \ucc3d\uace0\uc5d0\uc11c \ub098\uac04 \ubb3c\uac74\uc744 \ub204\uac00 \ubc1b\uc544 \uac14\ub294\uc9c0 \uc54c\uace0 \uc2f6\ub300.",
                            L"\uc6d0\ubcf8\uc744 \uad6c\ud574 \uc8fc\uba74 \uac12\uc744 \uce58\ub974\uaca0\ub2e4\ub294\uad70. \ub3c8\uc774 \uc788\uc73c\uba74 \uc624\ub298 \ub2f9\uc7a5 \uc57d\ub3c4 \uc300\ub3c4 \uc0b4 \uc218 \uc788\uc5b4. \uadf8\ub798\uc11c \ub0b4\uac00 \ub124\uac8c 40\ub0e5\uc744 \ubd80\ub974\ub294 \uac70\uc57c.",
                            L"\uadf8 \uc0c1\ud68c\uac00 \uc774\ub984\uc744 \uc54c\uba74 \ubb58 \ud560 \uac74\ub370?",
                            L"\ubc00\ub9b0 \uc57d\uac12\uc744 \ubc1b\uaca0\ub2e4\uace0 \ubcf4\uc99d\uc778 \uc9d1\ubd80\ud130 \ucc3e\uc544\uac08 \uc218\ub3c4 \uc788\uc9c0. \ub0b4\uac8c \uc57d\uc18d\ud55c \uac74 \ub3c8\ubfd0\uc774\uc57c. \ub124\uac00 \uc0ac\ubcf8\uc744 \uac16\uace0 \uc788\uc5b4\ub3c4, \uc6d0\ubcf8\uc744 \uc0b0 \uc0ac\ub78c\uc774 \uadf8 \uc774\ub984\uc73c\ub85c \ud558\ub294 \uc77c\uae4c\uc9c0 \ub9c9\uc9c4 \ubabb\ud574.",
                            L"\uc774\uc548 \u00b7 40\ub0e5\uc740 \ub2f9\uc7a5 \uc4f8 \uc218 \uc788\uc9c0\ub9cc \uc0c1\ud68c\uac00 \ubcf4\uc99d\uc778\uc744 \uc555\ubc15\ud560 \uc218\ub3c4 \uc788\ub2e4.",
                            L"\ubd80\ub450 \uc0c1\ud68c\uac00 \uc57d\uc744 \ubc1b\uc544 \uac04 \uc0ac\ub78c\uacfc \ubcf4\uc99d\uc778\uc744 \ucc3e\uace0 \uc788\ub2e4. \uc6d0\ubcf8\uc744 \ud655\ubcf4\ud558\uba74 \ub3c8\uc744 \ubc1b\uc744 \uc218 \uc788\ub2e4.",
                        },
        };

        bool CanHearFrom(const Npc* npc)
        {
            return npc && npc->IsActive() && npc->health > 0 && npc->affinity >= -20;
        }

        struct TrailStop
        {
            int site;
            const wchar_t* destination;
            const wchar_t* objective;
            const wchar_t* reason;
            const wchar_t* speaker;
            const wchar_t* text;
            const wchar_t* choice;
            const wchar_t* result;
        };

        constexpr TrailStop TrailStops[] = {
            {
                4,
                L"\uc194\ubc14\ub78c \uac8c\uc2dc\ud310",
                L"[F] \uc194\ubc14\ub78c\uc5d0\uc11c \uc218\ub808\uafbc\uc758 \ud45c\uc2dd \ud655\uc778\ud558\uae30",
                L"\ubb34\uc5f0\ud56d\uc5d0\uc11c \uac74\uc9c4 \uc7a5\ubd80 \ub05d\uc5d0 \uc194\ubc14\ub78c \uc218\ub808\uafbc\uc758 \ub3c4\uc7a5\uc774 \uc788\ub2e4. \ud070\uae38\uc744 \ub530\ub77c \uc194\ubc14\ub78c\uc73c\ub85c \uac00 \ubcf4\uc790.",
                L"\uc194\ubc14\ub78c \uc0ac\ub0e5\uafbc\uc758 \ucabd\uc9c0",
                L"\uc7a5\ubd80\uc5d0 \ucc0d\ud78c \ub9e4\ub4ed \ub3c4\uc7a5\uc740 \uc774 \ub9c8\uc744 \uc218\ub808\uafbc \ud45c\uc2dd\uc774\uc624. \uc5ed\ubcd1\uc774 \ubc88\uc9c8 \ubb34\ub835 \uc57d \uc9d0\uc744 \uc2e3\uace0 \uae34\uae38 \uc8fc\ub9c9\uc5d0 \ub4e4\ub800\ub2e4\uace0 \ud588\uc18c. \uc8fc\ubaa8\uac00 \uc218\ub808 \uc0af\uc744 \uc801\uc5b4 \ub454 \ucc45\uc774 \uc788\uc744 \uac70\uc694.",
                L"\ud45c\uc2dd\uc744 \uc801\uace0 \uae34\uae38\ub85c \uac04\ub2e4",
                L"\uc194\ubc14\ub78c\uc5d0\uc11c \uc218\ub808\uafbc\uc758 \ud45c\uc2dd\uc744 \ud655\uc778\ud588\ub2e4. \uae34\uae38 \uc8fc\ub9c9\uc758 \uae30\ub85d\uc744 \ucc3e\uc544\ubcf4\uc790.",
            },
            {
                5,
                L"\uae34\uae38 \uac8c\uc2dc\ud310",
                L"[F] \uae34\uae38\uc5d0\uc11c \uc8fc\ub9c9\uc758 \ud1b5\ud589 \uae30\ub85d \ud655\uc778\ud558\uae30",
                L"\uc194\ubc14\ub78c \uc218\ub808\uafbc\uc740 \uae34\uae38 \uc8fc\ub9c9\uc5d0 \ub4e4\ub800\ub2e4. \uac8c\uc2dc\ud310\uc5d0\uc11c \uc8fc\ub9c9\uc774 \ub0a8\uae34 \ud1b5\ud589 \uae30\ub85d\uc744 \ucc3e\uc544\ubcf4\uc790.",
                L"\uae34\uae38 \uc8fc\ub9c9\uc758 \ud1b5\ud589 \uae30\ub85d",
                L"\uc57d \uc0c1\uc790 \uc5f4\ub450 \uada4. \uc194\ubc14\ub78c \uc218\ub808. \uc624\ub298 \ubc24\uc740 \uad00\ubb38\uc744 \ud53c\ud574 \uc740\uc194 \ucabd\uc73c\ub85c \uac04\ub2e4\uace0 \ud568. \uc0af\uc740 \ub4e4\uc0d8\uc5d0 \ub3cc\uc544\uc624\uba74 \uce58\ub974\uae30\ub85c \ud588\uc74c.",
                L"\ud1b5\ud589 \uae30\ub85d\uc744 \uc62e\uaca8 \uc801\uace0 \uc740\uc194\ub85c \uac04\ub2e4",
                L"\uc218\ub808\uac00 \uad00\ubb38\uc744 \ud53c\ud574 \uc740\uc194\ub85c \uac14\ub2e4. \uadf8\ub0a0 \ubc24 \uc218\ub808\ub97c \ubcf8 \uc0ac\ub78c\uc774 \uc788\ub294\uc9c0 \uc54c\uc544\ubcf4\uc790.",
            },
            {
                6,
                L"\uc740\uc194 \uac8c\uc2dc\ud310",
                L"[F] \uc740\uc194\uc5d0\uc11c \ubaa9\uaca9\uc790\uc758 \uc99d\uc5b8 \ud655\uc778\ud558\uae30",
                L"\uae34\uae38\uc744 \ub5a0\ub09c \uc218\ub808\ub294 \uc740\uc194\ub85c \ud5a5\ud588\ub2e4. \uac8c\uc2dc\ud310\uc5d0 \ub0a8\uae34 \ubaa9\uaca9\uc790\uc758 \ucabd\uc9c0\ub97c \ud655\uc778\ud558\uc790.",
                L"\uc740\uc194 \uc8fc\ubbfc\uc758 \ucabd\uc9c0",
                L"\uc57d \uc0c1\uc790 \uc704\uc5d0 \uc5f4 \uc624\ub978 \uc0ac\ub78c\ub4e4\uc774 \ub204\uc6cc \uc788\uc5c8\uc18c. \uadf8\ub0a0 \ub3c4\ub9dd\uce5c \uc0ac\ub78c \uc911\uc5d0 \uc544\uc9c1 \ub4e4\uc0d8\uc5d0 \uc0ac\ub294 \uc774\uac00 \uc788\uc18c. \uadf8 \uc0ac\ub78c\ub4e4 \uc774\ub984\ub9cc\uc740 \ud568\ubd80\ub85c \ubd99\uc774\uc9c0 \ub9d0\uc544 \uc8fc\uc2dc\uc624.",
                L"\uc99d\uc5b8\uc744 \ucc59\uaca8 \ub4e4\uc0d8\uc73c\ub85c \uac04\ub2e4",
                L"\uc218\ub808\ub294 \uc57d\uacfc \ud658\uc790\ub97c \ud568\uaed8 \uc2e4\uc5b4 \ub0a0\ub790\ub2e4. \ub4e4\uc0d8\uc5d0\uc11c \ubb34\uc5c7\uc744 \uc54c\ub9b4\uc9c0 \uc815\ud558\uc790.",
            },
            {
                8,
                L"\ub4e4\uc0d8 \uac8c\uc2dc\ud310",
                L"[F] \ub4e4\uc0d8\uc5d0 \ubd99\uc77c \uc218\uc0c9 \uacf5\uace0 \uacb0\uc815\ud558\uae30",
                L"\uc2e4\uc885\uc790\uc758 \uac00\uc871\uc740 \uc774\ub984\uc744 \uc54c\uc544\uc57c \ucc3e\uc744 \uc218 \uc788\ub2e4. \uc218\ub808\uc5d0 \ud0d4\ub358 \uc0ac\ub78c \uc911\uc5d0\ub294 \uc9c0\uae08\ub3c4 \uc2e0\ubd84\uc744 \uc228\uae30\uace0 \uc0ac\ub294 \uc774\uac00 \uc788\ub2e4.",
                L"\ub4e4\uc0d8\uc758 \uc218\uc0c9 \uacf5\uace0",
                L"\uc7a5\ubd80\uc640 \uc99d\uc5b8\uc744 \ub9de\ucdb0 \ubcf4\ub2c8 \uc218\ub808\uc5d0 \ud0c4 \uc0ac\ub78c\ub4e4\uc758 \uc774\ub984\uc744 \uc801\uc744 \uc218 \uc788\ub2e4. \uc774\ub984\uc744 \uac78\uba74 \uac00\uc871\uc774 \uc54c\uc544\ubcf4\uaca0\uc9c0\ub9cc \uc228\uc740 \uc0ac\ub78c\ub4e4\uc758 \uc2e0\uc6d0\ub3c4 \ub4dc\ub7ec\ub09c\ub2e4. \uae38\ub9cc \ub0a8\uae30\uba74 \ucc3e\ub294 \ub370 \uc2dc\uac04\uc774 \ub354 \uac78\ub9b4 \uac83\uc774\ub2e4.",
                nullptr,
                nullptr,
            },
        };

        constexpr size_t TrailClueCount = std::size(TrailStops) - 1;
        constexpr int GingilVillage = 2;
        constexpr int GingilKeeperSlot = 10;
        constexpr wchar_t GingilKeeperName[] = L"\ubcf5\ub840";

        struct ParcelLocation
        {
            float x, y;
            const wchar_t* label;
            const wchar_t* report;
        };

        constexpr ParcelLocation GingilLocations[] = {
            {-6, 0, L"\ubcf5\ub840\uc758 \uc57d \uafb8\ub7ec\ubbf8", L""},
            {0,
             8,
             L"\uc7a5\ud130 \uc57d \ub098\ub214 \uc790\ub9ac",
             L"\uc7a5\ud130 \uac8c\uc2dc\ud310 \uc67c\ucabd \uc544\ub798\uc758 \uc57d \ub098\ub214 \uc790\ub9ac\uc5d0\uc11c F\ub85c \uafb8\ub7ec\ubbf8\ub97c \uac74\ub124\uc790."},
            {14,
             0,
             L"\ube44\ud0c8\uc9d1 \uc57d \ubc1b\ub294 \uc790\ub9ac",
             L"\uc7a5\ud130 \uac8c\uc2dc\ud310 \uc624\ub978\ucabd \uc544\ub798\ub85c \ub09c \uae38 \ub05d\uc5d0\uc11c F\ub85c \uafb8\ub7ec\ubbf8\ub97c \ub0b4\ub824\ub193\uc790."},
            {0,
             8,
             L"\uc7a5\ud130\uc5d0 \ub3c4\ucc29\ud55c \uc57d \uafb8\ub7ec\ubbf8",
             L"\uc7a5\ud130\uc5d0\uc11c \uc57d\uc744 \ud55c \ucca9\uc529 \ub098\ub234\ub2e4. \uc904\uc5d0 \uc120 \uc0ac\ub78c\ub4e4\uc740 \uc624\ub298 \uc57d\uc744 \ubc1b\uc558\uc9c0\ub9cc, \ube44\ud0c8\uc9d1 \ubaab\uc740 \ub530\ub85c \ub0a8\uc9c0 \uc54a\uc558\ub2e4."},
            {14,
             0,
             L"\ube44\ud0c8\uc9d1\uc5d0 \ub3c4\ucc29\ud55c \uc57d \uafb8\ub7ec\ubbf8",
             L"\uc7a5\ud130\uc5d0 \ub098\uc624\uc9c0 \ubabb\ud55c \ube44\ud0c8\uc9d1\uc5d0 \uc57d\uc774 \ub2ff\uc558\ub2e4. \uc7a5\ud130\uc5d0\uc11c \uae30\ub2e4\ub9b0 \uc0ac\ub78c\ub4e4\uc740 \ub2e4\uc74c \uc57d \uc218\ub808\ub97c \uae30\ub2e4\ub824\uc57c \ud55c\ub2e4."},
        };
        static_assert(std::size(GingilLocations) == size_t(GingilParcel::AtHillside) + 1);

        constexpr wchar_t ChapterTitle[] = L"\ubb3c\uae38 \uc544\ub798\uc758 \uc774\ub984\ub4e4";

        struct LedgerAftermathVisit
        {
            float x, y;
            const wchar_t* label;
            const wchar_t* notice;
            const wchar_t* haramLine;
            const wchar_t* directions;
        };

        constexpr LedgerAftermathVisit LedgerAftermathVisits[] = {
            {11.5f,
             16.5f,
             L"\uc7a5\ud130 \uc99d\uc5b8 \uc790\ub9ac",
             L"\uc7a5\ud130\uc5d0 \uac00\uc871\ub4e4\uc758 \uc99d\uc5b8\uc744 \ubc1b\uc744 \uc790\ub9ac\uac00 \uc0dd\uacbc\ub2e4. \uc7a5\ubd80\uc5d0 \uc801\ud78c \uc0ac\ub78c\ub4e4\uc758 \uc18c\uc2dd\uc744 \ub9de\ucdb0 \ubcfc \uc218 \uc788\uc9c0\ub9cc, \uc774\ub984\uc774 \ud37c\uc9c4 \ub4a4 \uc774\uacf3\uc5d0 \uc624\uae30\ub97c \uaebc\ub9ac\ub294 \uc0ac\ub78c\ub3c4 \uc788\ub2e4.",
             L"\ub3c4\uc724\ud55c\ud14c \uc6b0\ub9ac \uc5b4\uba38\ub2c8 \uc774\uc57c\uae30\ub97c \uc804\ud588\uc5b4. \uadf8\ub0a0 \uc218\ub808\ub97c \ubcf8 \uc0ac\ub78c\ud558\uace0 \ub300\uc870\ud574 \ubcf4\ub824\uace0. \uadf8\ub7f0\ub370 \uc9d1\uae4c\uc9c0 \ucc3e\uc544\uc640 \ub530\uc9c0\ub294 \uc0ac\ub78c\ud55c\ud14c\ub294 \ubb50\ub77c\uace0 \ud574\uc57c \ud560\uc9c0 \ubaa8\ub974\uaca0\uc5b4.",
             L"\uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0\uc11c \uc67c\ucabd \uc544\ub798\ub85c \uac00\uba74 \uc99d\uc5b8\uc744 \ubaa8\uc73c\ub294 \uc790\ub9ac\uac00 \uc788\ub2e4."},
            {21.5f,
             15.5f,
             L"\ud1b5\uc81c\uc120 \uc606 \uc811\uc218\ucc98",
             L"\uad00\uccad\uc740 \uae30\ub85d\uc744 \uacf5\uac1c\ud558\uae30 \uc804\uc5d0 \uac00\uc871\uc758 \ub9d0\uc744 \ub530\ub85c \ubc1b\ub294\ub2e4. \uc811\uc218\ud45c\uc5d0\ub294 \ucc28\ub840\ub9cc \uc801\ud600 \uc788\ub2e4. \uac00\uc871\ub4e4\uc740 \uacf5\uac1c\ub41c \uc790\ub9ac\uc5d0\uc11c \uc11c\ub85c\uc758 \ub9d0\uc744 \ub9de\ucdb0 \ubcf4\uae30\ub294 \uc5b4\ub835\ub2e4.",
             L"\uc774\ub984\uc740 \ucc45\uc5d0\ub9cc \uc801\ub294\ub300. \uc5b4\uba38\ub2c8\uac00 \uc0ac\ub78c\ub4e4 \uc55e\uc5d0 \ub098\uc11c\uc9c0 \uc54a\uc544\ub3c4 \ub3fc\uc11c \ub2e4\ud589\uc774\uc9c0. \uadf8\ub798\ub3c4 \uc6b0\ub9ac \ub9d0\uc774 \uae30\ub85d\uc5d0 \uc81c\ub300\ub85c \ub0a8\uc558\ub294\uc9c0\ub294 \ubcfc \uc218 \uc5c6\ub300.",
             L"\ubc30\uc218\ub85c \uc785\uad6c\uc758 \uc606\uae38\ub85c \uac00\uba74 \uad00\uccad \uc811\uc218\ucc98\uac00 \uc788\ub2e4."},
            {29.5f,
             20.5f,
             L"\ubd80\ub450 \uc57d\uac12 \uc7a5\ubd80",
             L"\ubd80\ub450\uc5d0 \uc61b \uc57d\uac12\uc744 \ud655\uc778\ud558\ub77c\ub294 \uae00\uc774 \ubd99\uc5c8\ub2e4. \uc7a5\ud130\uc5d0\uc11c\ub294 \uc7a5\ubd80\uac00 \uacf5\uac1c\ub418\uc9c0 \uc54a\uc558\uc9c0\ub9cc, \ubcf4\uc99d\uc744 \uc130\ub358 \uc9d1\uc5d0\ub294 \uc57d\uac12\uc744 \ub2e4\uc2dc \ubb3c\uc744 \uc218 \uc788\ub2e4\ub294 \ub9d0\uc774 \ub3cc\uace0 \uc788\ub2e4.",
             L"\uc5b4\uba38\ub2c8 \uc774\ub984\uc740 \uc7a5\ud130\uc5d0 \uc548 \ubd99\uc5c8\uc5b4. \uadf8\ub7f0\ub370 \uc0c1\ud68c\uc5d0\uc11c \uc5f4\ub450 \ud574 \uc804 \ubcf4\uc99d\uc744 \ubb3c\uc73c\ub7ec \uc654\uc5b4. \uadf8\ub54c \uc57d\uc744 \ubc1b\uc740 \uc0ac\ub78c\uc740 \ub530\ub85c \uc788\ub294\ub370, \uc6b0\ub9ac\uac00 \uac1a\uac8c \ub418\ub294 \uac74 \uc544\ub2d0\uae4c.",
             L"\ud3d0\uc120 \ubd80\ub450 \uc544\ub798\ucabd \uae38\uc5d0\uc11c \uc0c1\ud68c\uc758 \uae00\uc744 \ubcfc \uc218 \uc788\ub2e4."},
        };
        static_assert(std::size(LedgerAftermathVisits) == size_t(RecordChoice::Sold));

        const LedgerAftermathVisit& LedgerAftermathFor(RecordChoice choice)
        {
            return LedgerAftermathVisits[size_t(choice) - 1];
        }

        struct AftermathBeat
        {
            int resident;
            const wchar_t* speaker;
            const wchar_t* action;
            const wchar_t* reason;
            const wchar_t* text;
            const wchar_t* note;
            const wchar_t* choice;
            const wchar_t* result;
        };

        constexpr AftermathBeat TrailAftermath[] = {
            {0,
             L"\uc900\uce58",
             L"\uc900\uce58\ub97c \ucc3e\uc544 \uacf5\uace0 \ub4a4\uc5d0 \ubb34\uc2a8 \uc77c\uc774 \uc788\uc5c8\ub294\uc9c0 \ub4e3\uae30",
             L"\uc774\ub984\uc744 \ubcf8 \uac00\uc871\ub4e4\uc774 \ub4e4\uc0d8\uc5d0 \ucc3e\uc544\uc654\ub2e4. \uacf5\uace0\uc5d0 \uc774\ub984\uc774 \uc624\ub978 \uc900\uce58\ub3c4 \ud560 \ub9d0\uc774 \uc788\ub2e4\uace0 \ud55c\ub2e4.",
             L"\ub0b4 \uc774\ub984\uc744 \ubcf4\uace0 \ub3cc\uc774 \ub538 \uc18c\ub2f4\uc774\uac00 \ucc3e\uc544\uc654\uc5b4. \uc544\ubc84\uc9c0\uac00 \ub9c8\uc9c0\ub9c9\uc5d0 \uc5b4\ub514\ub85c \uac14\ub294\uc9c0 \ubb3c\uc5c8\uc9c0. \uadf8\ub7f0\ub370 \uc57d\uc774 \uc0ac\ub77c\uc9c4 \uc77c\uae4c\uc9c0 \ub0b4 \ud0d3\uc774\ub77c\ub294 \uc18c\ubb38\uc774 \ub3cc\uc544. \uc624\ub298 \uc544\uce68\uc5d4 \ub9e1\ub358 \uc9d0\ub3c4 \ub2e4\ub978 \uc0ac\ub78c\uc5d0\uac8c \ub118\uacbc\ub354\uad70.",
             L"\uc900\uce58\uac00 \ub0a8\uae34 \ucabd\uc9c0. \uc18c\ub2f4\uc740 \uc544\ubc84\uc9c0 \ub3cc\uc774\ub97c \ucc3e\uc73c\ub7ec \uc654\ub2e4. \uc900\uce58\ub294 \uc57d\uc744 \ud6d4\ucce4\ub2e4\ub294 \uc18c\ubb38 \ub54c\ubb38\uc5d0 \uc9d0 \ub098\ub974\ub294 \uc77c\uc744 \uc783\uc5c8\ub2e4.",
             L"\uc900\uce58\uc758 \uc0ac\uc815\uc744 \ub4e3\uace0 \uacf5\uace0\ub97c \ubcf4\uc644\ud558\uae30\ub85c \ud55c\ub2e4",
             L"\uc774\ub984 \ub355\ubd84\uc5d0 \uac00\uc871\uc740 \ub2e8\uc11c\ub97c \uc5bb\uc5c8\ub2e4. \uc900\uce58\ub294 \uc77c\uac10\uc744 \uc783\uc5c8\ub2e4. \ub204\uac00 \ubb34\uc2a8 \uc77c\uc744 \ud588\ub294\uc9c0 \ubc1d\ud600\uc9c4 \ubc94\uc704\ubd80\ud130 \uacf5\uace0\uc5d0 \ub367\ubd99\uc774\uc790."},
            {-1,
             L"\ub4e4\uc0d8 \uac8c\uc2dc\ud310",
             L"\ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0 \ud655\uc778\ub41c \uc0ac\uc2e4 \ub367\ubd99\uc774\uae30",
             L"\uacf5\uace0\uc5d0 \uc624\ub978 \uc774\ub984\uc740 \uc57d \uc218\ub808\uc5d0 \ud0d4\ub358 \uc0ac\ub78c\ub4e4\uc774\ub2e4. \ub204\uac00 \uc57d\uc744 \ube7c\ub3cc\ub838\ub294\uc9c0\ub294 \uadf8 \uba85\ub2e8\ub9cc\uc73c\ub85c \uc54c \uc218 \uc5c6\ub2e4.",
             L"\uc18c\ub2f4\uc774 \ucc3e\uc544\uc628 \ub2e8\uc11c\ub294 \ub0a8\uae38 \uc218 \uc788\ub2e4. \ub300\uc2e0 \uc57d \uc218\ub808\uc5d0 \ud0d4\ub2e4\ub294 \uae30\ub85d\ub9cc\uc73c\ub85c \uc57d\uc774 \uc0ac\ub77c\uc9c4 \ucc45\uc784\uc744 \ubb3c\uc744 \uc218 \uc5c6\ub2e4\uace0 \uc368 \ub450\uc790.",
             L"",
             L"\uc218\uc0c9 \ub2e8\uc11c\ub294 \ub0a8\uae30\uace0 \ud655\uc778\ub41c \uc0ac\uc2e4\uc744 \ub367\ubd99\uc778\ub2e4",
             L"\ub4e4\uc0d8 \uacf5\uace0\uc5d0 \uc815\uc815\ubb38\uc744 \ub367\ubd99\uc600\ub2e4. \uc18c\ub2f4\uc740 \uc218\uc0c9\uc744 \uacc4\uc18d\ud560 \uc218 \uc788\ub2e4. \uc900\uce58\uac00 \uc783\uc740 \uc77c\uac10\uc740 \uc544\uc9c1 \ub3cc\uc544\uc624\uc9c0 \uc54a\uc558\ub2e4."},
            {1,
             L"\uc18c\ub2f4",
             L"\uc18c\ub2f4\uc744 \ub9cc\ub098 \uac00\uc871\uc774 \ucc3e\ub294 \ub2e8\uc11c \ub4e3\uae30",
             L"\uae38\ub9cc \uc801\uc740 \uacf5\uace0\ub97c \uc77d\uace0 \uc18c\ub2f4\uc774 \ub4e4\uc0d8\uc5d0 \uc654\ub2e4. \ub204\uad6c\uc5d0\uac8c \uc544\ubc84\uc9c0 \uc18c\uc2dd\uc744 \ubb3c\uc5b4\uc57c \ud560\uc9c0 \ubab0\ub77c \uc7a5\ud130\ub97c \ub3cc\uace0 \uc788\ub2e4.",
             L"\uc544\ubc84\uc9c0 \ub3cc\uc774\uac00 \uadf8\ub0a0 \uc57d \uc218\ub808\ub97c \ud0d4\ub2e4\uace0 \ub4e4\uc5c8\uc5b4\uc694. \uae38\uc740 \uc5ec\uae30\uae4c\uc9c0 \uc774\uc5b4\uc9c0\ub294\ub370 \ub204\uac00 \ud568\uaed8 \uc788\uc5c8\ub294\uc9c0 \ubaa8\ub974\uaca0\uc5b4\uc694. \uc800\ub97c \ub9cc\ub098\uae30 \uc5b4\ub835\ub2e4\uba74 \ucabd\uc9c0\ub77c\ub3c4 \ubc1b\uc744 \uc218 \uc788\uc744\uae4c\uc694?",
             L"\uc18c\ub2f4\uc774 \ub0a8\uae34 \ucabd\uc9c0. \uc544\ubc84\uc9c0 \ub3cc\uc774\uc758 \uc18c\uc2dd\uc744 \uc54c\uace0 \uc788\ub294 \uc0ac\ub78c\uc5d0\uac8c \uc9c1\uc811 \ub2f5\uc744 \ub4e3\uace0 \uc2f6\ub2e4. \uacf5\uac1c \ub2f5\ubcc0\uc740 \ud544\uc694 \uc5c6\ub2e4.",
             L"\ubaa9\uaca9\uc790\uc5d0\uac8c \ub530\ub85c \uc18c\uc2dd\uc744 \uc804\ud574\ub3c4 \ub418\ub294\uc9c0 \ubb3b\ub294\ub2e4",
             L"\uc18c\ub2f4\uc740 \uc544\ubc84\uc9c0 \uc18c\uc2dd\ub9cc \ub4e3\uace0 \uc2f6\uc5b4 \ud55c\ub2e4. \uadf8\ub0a0 \uc218\ub808\uc5d0 \ud0d4\ub358 \uc900\uce58\uc5d0\uac8c \uc5b4\ub5a4 \ub9d0\uc744 \uc804\ud574\ub3c4 \ub420\uc9c0 \ubb3c\uc5b4\ubcf4\uc790."},
            {0,
             L"\uc900\uce58",
             L"\uc900\uce58\uc5d0\uac8c \uc18c\ub2f4\uc5d0\uac8c \uc804\ud560 \ub9d0 \ubb3b\uae30",
             L"\uacf5\uace0\uc5d0 \ubaa9\uaca9\uc790\uc758 \uc774\ub984\uc740 \uc5c6\ub2e4. \uc900\uce58\uac00 \ub3d9\uc758\ud55c \uc774\uc57c\uae30\ub9cc \uac00\uc871\uc5d0\uac8c \uc804\ud560 \uc218 \uc788\ub2e4.",
             L"\ub3cc\uc774\ub294 \uc740\uc194\uc5d0\uc11c \uc218\ub808\ub97c \ub0b4\ub824 \ub098\ub8fb\ubc30\ub97c \ud0d4\uc5b4. \uadf8 \uc598\uae30\ub9cc \uc18c\ub2f4\uc774\uc5d0\uac8c \uc804\ud574 \uc918. \ub0b4\uac00 \uc218\ub808\uc5d0 \uc788\uc5c8\ub2e4\ub294 \ub9d0\uc740 \uac8c\uc2dc\ud310\uc5d0 \uc62c\ub9ac\uc9c0 \ub9d0\uace0.",
             L"\uc900\uce58\uac00 \ub0a8\uae34 \ubd09\ud55c \ucabd\uc9c0. \ub3cc\uc774\ub294 \uc740\uc194\uc5d0\uc11c \ub098\ub8fb\ubc30\ub97c \ud0d4\ub2e4. \uc774 \uc18c\uc2dd\uc740 \uc18c\ub2f4\uc5d0\uac8c\ub9cc \uc804\ud574 \uc8fc\uba74 \uc88b\uaca0\ub2e4.",
             L"\uc900\uce58\uac00 \ud5c8\ub77d\ud55c \uc18c\uc2dd\ub9cc \ub2f4\uc544 \uc18c\ub2f4\uc5d0\uac8c \uc804\ud55c\ub2e4",
             L"\uc18c\ub2f4 \uc55e\uc73c\ub85c \ubd09\ud55c \ucabd\uc9c0\ub97c \ub0a8\uacbc\ub2e4. \uc18c\ub2f4\uc740 \uc740\uc194 \ub098\ub8e8\ub97c \ucc3e\uc544\ubcfc \uc218 \uc788\uace0, \uac8c\uc2dc\ud310\uc5d0\ub294 \ubaa9\uaca9\uc790\uc758 \uc774\ub984\uc774 \ub0a8\uc9c0 \uc54a\uc558\ub2e4."},
        };

        static_assert(std::size(TrailAftermath) == 2 * TrailAftermathStepCount);
        constexpr int AftermathVillage = 4;
        constexpr int FirstAftermathResidentSlot = 10;

        const AftermathBeat& AftermathFor(TrailNotice notice, int step)
        {
            return TrailAftermath[(notice == TrailNotice::Names ? 0 : TrailAftermathStepCount) + step];
        }

        std::string JsonWide(const std::wstring& text)
        {
            // Keep source/log encoding independent of the Windows code page.
            const char hex[] = "0123456789abcdef";
            std::string out = "\"";
            for (wchar_t c : text)
            {
                unsigned code = static_cast<unsigned short>(c);
                if (c == L'"' || c == L'\\')
                {
                    out += '\\';
                    out += char(c);
                }
                else if (code < 32 || code > 126)
                {
                    out += "\\u";
                    for (int shift = 12; shift >= 0; shift -= 4)
                    {
                        out += hex[(code >> shift) & 15];
                    }
                }
                else
                {
                    out += char(c);
                }
            }
            return out + "\"";
        }

        struct Settlement
        {
            const char* id;
            const wchar_t* name;
            const char* kind;
            Level::Position center;
            float radius;
        };

        const std::array<Settlement, WorldLayout::VillageCount>& Settlements()
        {
            static const std::array<Settlement, WorldLayout::VillageCount> places = {
                {{"muyeon", WorldLayout::VillageName(0), "village", WorldLayout::VillageCenter(0), 18},
                 {"solbaram", WorldLayout::VillageName(1), "village", WorldLayout::VillageCenter(1), 18},
                 {"gingil", WorldLayout::VillageName(2), "village", WorldLayout::VillageCenter(2), 18},
                 {"eunsol", WorldLayout::VillageName(3), "village", WorldLayout::VillageCenter(3), 18},
                 {"deulsaem", WorldLayout::VillageName(4), "village", WorldLayout::VillageCenter(4), 18}}};
            return places;
        }

        const char* MoodKeys[] = {
            "conflict", "wounded", "flooded", "controlled", "restless", "busy", "quiet", "uninhabited"};

        int SettlementAt(const Level::Position& position)
        {
            return WorldLayout::VillageAt(position);
        }

        const char* SettlementId(int index)
        {
            return index < 0 ? "wilderness" : Settlements()[size_t(index)].id;
        }

        const char* JobKey(Job job)
        {
            const char* names[] = {"engineer",
                                   "clerk",
                                   "guard",
                                   "broker",
                                   "apprentice",
                                   "hunter",
                                   "raider",
                                   "merchant",
                                   "scholar",
                                   "resident"};
            return names[int(job)];
        }

        const char* ActionKey(Action action)
        {
            const char* names[] = {"rest",
                                   "hunt",
                                   "raid",
                                   "trade",
                                   "study",
                                   "investigate",
                                   "return",
                                   "patrol",
                                   "dead",
                                   "defend",
                                   "travel"};
            return names[int(action)];
        }
    } // namespace

    const wchar_t* World::JobLabel(Job job)
    {
        const wchar_t* names[] = {L"\uc218\ub85c \uae30\uc220\uc790",
                                  L"\uc870\ud569 \uae30\ub85d\uc6d0",
                                  L"\uc870\uc0ac\uad00",
                                  L"\uc911\uac1c\uc0c1",
                                  L"\uc218\uc2b5 \uc218\ub9ac\uacf5",
                                  L"\uc0ac\ub0e5\uafbc",
                                  L"\uc57d\ud0c8\uc790",
                                  L"\uc0c1\uc778",
                                  L"\ud559\uc790",
                                  L"\uc8fc\ubbfc"};
        return names[int(job)];
    }

    const wchar_t* World::ActionLabel(Action action)
    {
        const wchar_t* names[] = {L"\ubab8 \ucd94\uc2a4\ub974\uae30",
                                  L"\uc0ac\ub0e5",
                                  L"\uc57d\ud0c8",
                                  L"\uac70\ub798",
                                  L"\uae68\ub2ec\uc74c \ucc3e\uae30",
                                  L"\uc870\uc0ac",
                                  L"\uadc0\ud658",
                                  L"\uc21c\ucc30",
                                  L"\uc0ac\ub9dd",
                                  L"\ub9de\uc11c\uae30",
                                  L"\ub9c8\uc744 \uac04 \uc774\ub3d9"};
        return names[int(action)];
    }

    World::Position World::Reachable(const Position& requested) const
    {
        for (int ring = 0; ring < Level::MapSize; ++ring)
        {
            for (int y = -ring; y <= ring; ++y)
            {
                for (int x = -ring; x <= ring; ++x)
                {
                    if (std::abs(x) != ring && std::abs(y) != ring)
                    {
                        continue;
                    }
                    Position p = {
                        std::floor(requested.x) + x + .5f, std::floor(requested.y) + y + .5f, requested.z};
                    if (level.Walkable(p.x, p.y))
                    {
                        return p;
                    }
                }
            }
        }
        return level.Player().WorldPosition();
    }

    World::Position World::Site(int index) const
    {
        return level.Scene().Get(sites[index]).WorldPosition();
    }

    ActorId World::Holder(ActorId artifact) const
    {
        const Actor* node = level.Scene().Find(artifact);
        return node && node->ParentId() != worldRoot ? node->ParentId() : InvalidActorId;
    }

    void World::Transfer(ActorId artifact, ActorId holder)
    {
        Actor& node = level.Scene().Get(artifact);
        level.Scene().Reparent(artifact, holder ? holder : worldRoot, true);
        if (holder)
        {
            node.SetLocalPosition({0, 0, artifact == ledger ? 72.0f : 88.0f});
        }
    }

    void World::Event(const std::wstring& text, bool notifyPlayer)
    {
        history.push_front(Clock() + L"  " + text);
        if (history.size() > 6)
        {
            history.pop_back();
        }
        if (notifyPlayer)
        {
            level.message = text;
            level.messageTime = 6;
        }
        Perf::Count(Perf::Counter::StoryEvents);
    }

    Npc* World::Person(int definitionId) const
    {
        for (Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            if (npc->variant == definitionId)
            {
                return npc;
            }
        }
        return nullptr;
    }

    size_t World::NextLedgerAccount() const
    {
        static_assert(std::size(LedgerAccounts) == decltype(ledgerAccountsHeard){}.size());
        for (size_t i = 0; i < ledgerAccountsHeard.size(); ++i)
        {
            if (!ledgerAccountsHeard[i])
            {
                return i;
            }
        }
        return ledgerAccountsHeard.size();
    }

    size_t World::UnheardLedgerAccount(const Npc* npc) const
    {
        if (!npc)
        {
            const size_t index = NextLedgerAccount();
            return index < std::size(LedgerAccounts) && !CanHearFrom(Person(LedgerAccounts[index].person))
                       ? index
                       : std::size(LedgerAccounts);
        }

        for (size_t i = 0; i < std::size(LedgerAccounts); ++i)
        {
            if (npc->variant == LedgerAccounts[i].person && !ledgerAccountsHeard[i] && CanHearFrom(npc))
            {
                return i;
            }
        }
        return std::size(LedgerAccounts);
    }

    void World::ReactToPlayer(const std::wstring& result)
    {
        consequence = result;
        logTime = 0;
        for (Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            if (npc->variant < 5 && npc->health > 0)
            {
                npc->thinkTime = 0;
            }
        }
        Perf::Count(Perf::Counter::QuestTransitions);
        Event(L"\ub0b4 \ud589\ub3d9\uc758 \uacb0\uacfc: " + result);
    }

    void World::UpdateQuest()
    {
        Perf::Scope scope(Perf::Cpu::QuestUpdate);
        const int hideStep = level.stats.hides < HideOrder ? GatherHides : DeliverHides;
        const int trailStep = FirstTrailStep + int(trailClues) + (trailNotice != TrailNotice::None ? 1 : 0) +
                              trailAftermathStep;
        const int next = hideJob == HideJob::Offered               ? TakeHideJob
                         : hideJob == HideJob::Accepted            ? hideStep
                         : !briefed                                ? MeetMira
                         : !drainInspected                         ? InspectDrain
                         : !recoveredLedger || !recoveredKey       ? RecoverEvidence
                         : !copied                                 ? CopyLedger
                         : !ledgerAccountsHeard.all()              ? HearLedgerAccounts
                         : recordChoice == RecordChoice::Undecided ? DecideLedger
                         : !gateOpen                               ? OpenSluice
                         : !returned                               ? ReportSluice
                                                                   : trailStep;
        if (next != questStep)
        {
            questStep = next;
            Perf::Count(Perf::Counter::QuestTransitions);
            logTime = 0;
        }
    }

    std::wstring World::Objective() const
    {
        if (questStep >= FirstTrailStep)
        {
            if (trailNotice != TrailNotice::None && trailAftermathStep < TrailAftermathStepCount)
            {
                const auto& beat = AftermathFor(trailNotice, trailAftermathStep);
                if (beat.resident >= 0 && TrailAftermathTarget() == sites[TrailStops[TrailClueCount].site])
                {
                    return L"\ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0\uc11c \ub0a8\uaca8 \ub454 \ucabd\uc9c0 \ud655\uc778\ud558\uae30";
                }
                return beat.action;
            }
            return trailNotice == TrailNotice::None
                       ? TrailStops[trailClues].objective
                       : L"\uc218\ub808\uac00 \uc9c0\ub098\uac04 \uae38 \uc644\ub8cc. \uc0ac\ub0e5\u00b7\uac70\ub798\ub97c \ud558\uba70 \uc790\uc720\ub86d\uac8c \ud0d0\ud5d8\ud558\uc790.";
        }
        if (questStep == GatherHides)
        {
            return L"\uac00\uc8fd " + std::to_wstring(level.stats.hides) + L"/" + std::to_wstring(HideOrder) +
                   L" \u00b7 SPACE \uacf5\uaca9 / E \uc90d\uae30";
        }
        if (questStep == HearLedgerAccounts)
        {
            const auto& account = LedgerAccounts[NextLedgerAccount()];
            return L"\uc99d\uc5b8 " + std::to_wstring(ledgerAccountsHeard.count()) + L"/" +
                   std::to_wstring(ledgerAccountsHeard.size()) + L" \u00b7 " + account.title;
        }
        const wchar_t* goals[] = {
            L"[F] \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0\uc11c \uac00\uc8fd \uc77c\uac10 \ubc1b\uae30",
            nullptr,
            L"[F] \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0 \uac00\uc8fd \ub124 \uc7a5 \ub0a9\ud488\ud558\uae30",
            L"\ubbf8\ub77c\uc5d0\uac8c\uc11c \ubb3c\uc5d0 \uc7a0\uae34 \uace8\ubaa9 \uc0ac\uc815 \ub4e3\uae30",
            L"[F] \ubb34\ub108\uc9c4 \ubc30\uc218\ub85c\uc5d0\uc11c \ub3cc \uc544\ub798 \uc0b4\ud53c\uae30",
            L"[F] \ubc30\uc218\ub85c\uc5d0\uc11c \uc7a5\ubd80\uc640 \uc5f4\uc1e0 \ucc59\uae30\uae30",
            L"[F] \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0 \uc7a5\ubd80 \uc0ac\ubcf8 \ub0a8\uae30\uae30",
            nullptr,
            L"\uc7a5\ubd80\ub97c \ub204\uad6c\uc5d0\uac8c \ub9e1\uae38\uc9c0 \uacb0\uc815\ud558\uae30",
            L"[F] \uc61b \uc218\ubb38\uc744 \uc5f4\uc5b4 \ubb3c\uae38 \ub0b4\uae30",
            L"\ubbf8\ub77c\uc5d0\uac8c \ub3cc\uc544\uac00 \uc77c \ub9c8\uce5c \uac83 \uc54c\ub9ac\uae30",
        };
        static_assert(std::size(goals) == FirstTrailStep);
        return goals[questStep];
    }

    std::wstring World::ObjectiveHint() const
    {
        if (questStep == GatherHides)
        {
            return L"\uc0ac\uc2b4\uc744 \uc4f0\ub7ec\ub728\ub9b0 \ub4a4 E\ub85c \uac00\uc8fd\uc744 \uc8fc\uc6cc\uc57c \uc218\ub7c9\uc774 \uc624\ub978\ub2e4. \ub2e4\ub978 \uacf3\uc5d0\uc11c \uad6c\ud55c \uac00\uc8fd\ub3c4 \uc4f8 \uc218 \uc788\ub2e4.";
        }
        if (questStep == HearLedgerAccounts)
        {
            return L"\ub3c4\uc724\u00b7\ud558\ub78c\u00b7\uc138\ub77c\ud2b8\u00b7\uc774\uc548\uc5d0\uac8c \ubb3c\uc5b4\ubcf4\uc790. \ub4e4\uc740 \ub0b4\uc6a9\uc740 J \uc77c\uc9c0\uc5d0\uc11c \ub2e4\uc2dc \ubcfc \uc218 \uc788\ub2e4.";
        }
        if (questStep == DecideLedger)
        {
            return L"\uc7a5\ud130 R: \uacf5\uac1c \ud655\uc778 / \uc138\ub77c\ud2b8 \uacc1 T: \uad00\uccad / \uc774\uc548 \uacc1 T: \ud310\ub9e4";
        }
        if (questStep == RecoverEvidence)
        {
            return std::wstring(L"\uc7a5\ubd80 ") +
                   (recoveredLedger ? L"\ud655\ubcf4" : L"\ubbf8\ud655\ubcf4") + L" / \uc5f4\uc1e0 " +
                   (recoveredKey ? L"\ud655\ubcf4" : L"\ubbf8\ud655\ubcf4") +
                   L" \u00b7 \uae08\ube5b \ubaa9\ud45c \ud45c\uc2dc\ub97c \ub530\ub77c\uac00\uc790";
        }
        if (questStep == OpenSluice && !Holder(key))
        {
            return L"\uc5f4\uc1e0\uac00 \ub545\uc5d0 \ub5a8\uc5b4\uc838 \uc788\ub2e4. \uae08\ube5b \ud45c\uc2dc\ub97c \ub530\ub77c F\ub85c \ud68c\uc218\ud558\uc790";
        }
        if (questStep == OpenSluice && Holder(key) != level.Player().Id())
        {
            return L"\uc5f4\uc1e0\ub97c \ub9e1\uae34 \uc218\ub9ac\uacf5\uc774 \uc218\ubb38\uc73c\ub85c \uac04\ub2e4. \uc9c1\uc811 \uac00\uc11c \ud655\uc778\ud558\uc790";
        }
        return L"\uae08\ube5b \ud45c\uc2dc\ub294 \ud604\uc7ac \ubaa9\uc801\uc9c0 \u00b7 M \uc9c0\ub3c4 \uc804\ud658 \u00b7 J \uc758\ub8b0\uc640 \uc120\ud0dd \uacb0\uacfc";
    }

    std::wstring World::Consequence() const
    {
        std::wstring choice = recordChoice == RecordChoice::Public
                                  ? L"[\uacf5\uac1c \u00b7 \uac00\uc871\ub4e4\uc758 \uc99d\uc5b8]"
                              : recordChoice == RecordChoice::Authority
                                  ? L"[\uad00\uccad \u00b7 \ud604\uc7a5 \ud1b5\uc81c]"
                              : recordChoice == RecordChoice::Sold
                                  ? L"[\ud310\ub9e4 \u00b7 \uc6d0\ubcf8\uc740 \ubd80\ub450\ub85c]"
                                  : L"";
        return choice + (choice.empty() ? L"" : L" ") +
               (consequence.empty()
                    ? L"\ub2f9\uc2e0\uc774 \uc870\uc0ac\ub97c \uc2dc\uc791\ud558\uba74 \uc0ac\ub78c\ub4e4\uc774 \uc6c0\uc9c1\uc778\ub2e4."
                    : consequence);
    }

    ActorId World::ObjectiveTarget() const
    {
        if (questStep >= FirstTrailStep)
        {
            return trailNotice == TrailNotice::None ? sites[TrailStops[trailClues].site]
                                                    : TrailAftermathTarget();
        }
        if (questStep == TakeHideJob || questStep == DeliverHides)
        {
            return sites[2];
        }
        if (questStep == GatherHides)
        {
            return sites[OpeningHuntSite];
        }
        if (questStep == InspectDrain)
        {
            return sites[0];
        }
        auto artifactTarget = [&](ActorId artifact)
        {
            ActorId holder = Holder(artifact);
            return holder ? holder : artifact;
        };
        if (questStep == MeetMira || questStep == ReportSluice)
        {
            const Npc* mira = Person(0);
            return CanHearFrom(mira) ? mira->Id() : sites[2];
        }
        if (questStep == RecoverEvidence)
        {
            return artifactTarget(recoveredLedger ? key : ledger);
        }
        if (questStep == HearLedgerAccounts)
        {
            const Npc* npc = Person(LedgerAccounts[NextLedgerAccount()].person);
            return CanHearFrom(npc) ? npc->Id() : sites[2];
        }
        if (questStep == CopyLedger || questStep == DecideLedger)
        {
            return sites[2];
        }
        if (questStep == OpenSluice)
        {
            return Holder(key) ? sites[1] : key;
        }
        return InvalidActorId;
    }

    ObjectiveGuide World::Guide() const
    {
        Perf::Scope scope(Perf::Cpu::QuestUpdate);
        ObjectiveGuide guide;
        guide.step = questStep;
        guide.target = ObjectiveTarget();
        if (questStep >= FirstTrailStep)
        {
            if (trailNotice != TrailNotice::None)
            {
                if (const Actor* target = level.Scene().Find(guide.target))
                {
                    const auto& beat = AftermathFor(trailNotice, trailAftermathStep);
                    const auto* person = dynamic_cast<const Npc*>(target);
                    const Position hero = level.Player().WorldPosition();
                    const Position position = target->WorldPosition();
                    guide.action = Objective();
                    guide.destination = person ? person->name : TrailStops[TrailClueCount].speaker;
                    guide.reason =
                        beat.resident >= 0 && !person
                            ? L"\uc9c0\uae08\uc740 \uc9c1\uc811 \uc774\uc57c\uae30\ub97c \ub4e3\uae30 \uc5b4\ub835\ub2e4. \ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0 \ub0a8\uaca8 \ub454 \ucabd\uc9c0\ub97c \uc77d\uc5b4 \ubcf4\uc790."
                            : beat.reason;
                    guide.interactionKey = person ? 'E' : 'F';
                    guide.ready = person ? Distance(hero, position) < 1.5f && level.ClearLine(hero, position)
                                         : CanInspect(guide.target);
                    return guide;
                }
                guide.destination = L"\uc790\uc720 \ud0d0\ud5d8";
                guide.reason = AftermathFor(trailNotice, TrailAftermathStepCount - 1).result;
                guide.action =
                    L"1\uc7a5 \uc644\ub8cc \u00b7 J\uc5d0\uc11c \uc120\ud0dd \uacb0\uacfc \uc77d\uae30";
                return guide;
            }

            const TrailStop& stop = TrailStops[trailClues];
            guide.destination = stop.destination;
            guide.reason = stop.reason;
            guide.action = stop.objective;
            guide.interactionKey = 'F';
            if (const Actor* board = level.Scene().Find(guide.target))
            {
                const Position hero = level.Player().WorldPosition();
                guide.ready = Distance(hero, board->WorldPosition()) < 1.8f &&
                              level.ClearLine(hero, board->WorldPosition());
            }
            return guide;
        }
        const wchar_t* reasons[] = {
            L"\ube44\uac00 \uac20 \ubb34\uc5f0\ud56d\uc5d0 \ub3c4\ucc29\ud588\ub2e4. \uc57d \uc0c1\uc790 \uc6b4\ubc18\uc5d0 \uc4f8 \uac00\uc8fd\uc744 \uad6c\ud55c\ub2e4\ub294 \uc77c\uac10\uc774 \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0 \ubd99\uc5b4 \uc788\ub2e4.",
            L"\uc7a5\ud130 \ubc16 \ud070\uae38\uc744 \ub530\ub77c\uac00\uba74 \uc0ac\uc2b4\uc774 \ub098\uc624\ub294 \uae38\ubaa9\uc774 \uc788\ub2e4. \uc0ac\uc2b4\uc744 \uc7a1\uace0 \ub5a8\uc5b4\uc9c4 \uac00\uc8fd\uc744 \uc8fc\uc6cc \uac00\uc790.",
            L"\uc57d \uc0c1\uc790\ub97c \ubb36\ub294 \ub370 \uc4f8 \uac00\uc8fd\uc744 \ub2e4 \ubaa8\uc558\ub2e4. \uc7a5\ud130 \uac8c\uc2dc\ud310\uc73c\ub85c \ub3cc\uc544\uac00 \ub0a9\ud488\ud558\uace0 \ud488\uc0af\uc744 \ubc1b\uc790.",
            L"\uc57d \uc0c1\uc790\ub294 \ubb36\uc5c8\uc9c0\ub9cc \ub0ae\uc740 \uace8\ubaa9\uc73c\ub85c\ub294 \ub4e4\uc77c \uc218 \uc5c6\ub2e4. \uace8\ubaa9\uc744 \uc0b4\ud53c\ub358 \ubbf8\ub77c\uac00 \ub3c4\uc6c0\uc744 \uad6c\ud558\uace0 \uc788\ub2e4.",
            L"\ubbf8\ub77c\uac00 \ubb34\ub108\uc9c4 \ubc30\uc218\ub85c \uc544\ub798\uc5d0 \ubb54\uac00 \uac78\ub838\ub2e4\uace0 \ud588\ub2e4. \ub3cc \uc0ac\uc774\ub97c \uc0b4\ud3b4 \ubb3c\uae38\uc744 \ub9c9\uc740 \ubb3c\uac74\uc744 \ud655\uc778\ud558\uc790.",
            L"\ubbf8\ub77c\ub294 \ubc30\uc218\ub85c\ub97c \ubc1b\uce58\ub294 \uc911\uc774\ub2e4. \ubb3c\uc5d0 \uc7a0\uae30\uae30 \uc804\uc5d0 \uc7a5\ubd80\uc640 \uc218\ubb38 \uc5f4\uc1e0\ub97c \ucc3e\uc544 \uc8fc\uc790.",
            L"\uc774\ub984, \ubc1b\uc740 \uc57d\uc758 \uc591, \ubcf4\uc99d\uc778\uc774 \uc801\ud600 \uc788\ub2e4. \uc6d0\ubcf8\uc744 \ub118\uae30\uae30 \uc804\uc5d0 \uc0ac\ubcf8\ubd80\ud130 \ub9cc\ub4e4\uc5b4 \ub450\uc790.",
            L"\uac19\uc740 \uc774\ub984\uc774\ub77c\ub3c4 \uc0ac\ub78c\ub9c8\ub2e4 \uae30\uc5b5\ud558\ub294 \uc77c\uc774 \ub2e4\ub974\ub2e4. \uae08\ube5b \ud45c\uc2dc\ub97c \ub530\ub77c\uac00 \uc0ac\uc5f0\uc744 \ub4e3\uace0 \uc77c\uc9c0\uc5d0 \ub0a8\uae30\uc790.",
            L"\uac00\uc871\ub4e4\uc5d0\uac8c \uc54c\ub9b4\uc9c0, \uad00\uccad\uc758 \uc870\uc0ac\ub97c \ubbff\uc744\uc9c0, \ub3c8\uc744 \ubc1b\uc744\uc9c0 \uc9c1\uc811 \uacb0\uc815\ud574\uc57c \ud55c\ub2e4.",
            L"\uc5f4\uc1e0\ub85c \uc61b \uc218\ubb38\uc744 \uc5f4\uba74 \uc7a0\uae34 \uace8\ubaa9\uc744 \ub2e4\uc2dc \uae38\ub85c \uc4f8 \uc218 \uc788\ub2e4.",
            L"\ubb3c\uae38\uc774 \uc5f4\ub838\ub2e4. \ubbf8\ub77c\uc5d0\uac8c \ub3cc\uc544\uac00 \ubcf4\uc0c1\uc744 \ubc1b\uace0 \ub9c8\uc744\uc758 \ubcc0\ud654\ub97c \ud655\uc778\ud558\uc790."};
        static_assert(std::size(reasons) == FirstTrailStep);
        guide.reason = reasons[questStep];
        const Actor* target = level.Scene().Find(guide.target);
        if (!target)
        {
            guide.destination = L"\uc790\uc720 \ud0d0\ud5d8";
            guide.action =
                L"SPACE \uacf5\uaca9 \u00b7 E \uc804\ub9ac\ud488 \u00b7 T \uac70\ub798 \u00b7 TAB \ub2a5\ub825\uce58";
            return guide;
        }
        const Npc* person = dynamic_cast<const Npc*>(target);
        const Landmark* landmark = dynamic_cast<const Landmark*>(target);
        if (landmark)
        {
            guide.destination = landmark->site == 2   ? L"\uc7a5\ud130 \uac8c\uc2dc\ud310"
                                : landmark->site == 1 ? L"\uc61b \uc218\ubb38"
                                : landmark->site == 4 ? L"\uc194\ubc14\ub78c \uc0ac\ub0e5\uafbc \uac70\uc810"
                                                      : landmark->label;
        }
        else
        {
            guide.destination = person                   ? person->name
                                : guide.target == ledger ? L"\ubc30\uc218\ub85c\uc758 \uc7a5\ubd80"
                                                         : L"\ubc30\uc218\ub85c\uc758 \uc5f4\uc1e0";
        }
        float distance = Distance(level.Player().WorldPosition(), target->WorldPosition());
        if (questStep <= DeliverHides || questStep == InspectDrain)
        {
            guide.action = Objective();
            const bool hunting = questStep == GatherHides;
            guide.interactionKey = hunting ? 0 : 'F';
            guide.ready = hunting ? distance < OpeningHuntRadius
                                  : distance < 1.8f && level.ClearLine(level.Player().WorldPosition(),
                                                                       target->WorldPosition());
        }
        else if (questStep == MeetMira || questStep == ReportSluice)
        {
            guide.interactionKey = person ? 'E' : 'F';
            guide.ready =
                distance < (person ? 1.5f : 1.8f) &&
                (!person || level.ClearLine(level.Player().WorldPosition(), target->WorldPosition()));
            guide.action = questStep == MeetMira
                               ? (person ? L"[E] \ubbf8\ub77c\uc5d0\uac8c \uc0ac\uc815 \ub4e3\uae30"
                                         : L"[F] \uac8c\uc2dc\ud310 \uc758\ub8b0 \uc77d\uae30")
                               : (person ? L"[E] \ubbf8\ub77c\uc5d0\uac8c \uc644\ub8cc \ubcf4\uace0"
                                         : L"[F] \uac8c\uc2dc\ud310\uc5d0 \uc644\ub8cc \ubcf4\uace0");
        }
        else if (questStep == RecoverEvidence || (questStep == OpenSluice && !Holder(key)))
        {
            guide.interactionKey = 'F';
            guide.ready =
                distance < 1.5f && level.ClearLine(level.Player().WorldPosition(), target->WorldPosition());
            guide.action = guide.target == ledger ? L"[F] \uc7a5\ubd80 \ucc59\uae30\uae30"
                                                  : L"[F] \uc5f4\uc1e0 \ucc59\uae30\uae30";
        }
        else if (questStep == CopyLedger)
        {
            guide.interactionKey = 'F';
            guide.ready =
                distance < 1.8f && level.ClearLine(level.Player().WorldPosition(), target->WorldPosition());
            guide.action = L"[F] \uac8c\uc2dc\ud310\uc5d0\uc11c \uc7a5\ubd80 \uc0ac\ubcf8 \ub9cc\ub4e4\uae30";
        }
        else if (questStep == HearLedgerAccounts)
        {
            const auto& account = LedgerAccounts[NextLedgerAccount()];
            guide.interactionKey = person ? 'E' : 'F';
            guide.ready = distance < (person ? 1.5f : 1.8f) &&
                          level.ClearLine(level.Player().WorldPosition(), target->WorldPosition());
            guide.action =
                Objective() +
                (person ? L" \u00b7 [E] " + std::wstring(account.name) + L"\uc5d0\uac8c \ub4e3\uae30"
                        : L" \u00b7 [F] \ub0a8\uaca8\uc9c4 \uba54\ubaa8 \uc77d\uae30");
        }
        else if (questStep == DecideLedger)
        {
            guide.ready = distance <= WorldLayout::MarketRadius;
            guide.action =
                L"R \uacf5\uac1c \ud655\uc778 / \uc138\ub77c\ud2b8 \uacc1 T \uad00\uccad / \uc774\uc548 \uacc1 T \ud310\ub9e4 \u00b7 H\ub85c \uacb0\uacfc \ube44\uad50";
        }
        else if (questStep == OpenSluice)
        {
            bool delegated = Holder(key) != level.Player().Id();
            guide.interactionKey = delegated ? 0 : 'F';
            guide.ready = !delegated && CanInspect(guide.target);
            guide.action =
                delegated
                    ? L"\uc5f4\uc1e0\ub97c \ub9e1\uae34 \uc218\ub9ac\uacf5\uc774 \uc624\ub294 \uc911\uc774\ub2e4. \uc218\ubb38\uc5d0\uc11c \uae30\ub2e4\ub9ac\uc790."
                    : L"[F] \uc5f4\uc1e0\ub85c \uc61b \uc218\ubb38 \uc5f4\uae30";
        }
        return guide;
    }

    void World::ChooseRecord(RecordChoice choice)
    {
        if (recordChoice != RecordChoice::Undecided || !ledgerAccountsHeard.all())
        {
            return;
        }
        recordChoice = choice;
        if (choice == RecordChoice::Public)
        {
            Disclose(nullptr);
            if (Npc* clerk = Person(1))
            {
                clerk->line =
                    L"\ub2f9\uc2e0\uc774 \uc774\ub984\uc744 \uaebc\ub0b4 \uc900 \ub355\uc5d0 \uac00\uc871\ub4e4\uc774 \ubaa8\uc774\uace0 \uc788\uc5b4. \ud558\uc9c0\ub9cc \uc228\uace0 \uc2f6\uc740 \uc0ac\ub78c\ub3c4 \uc788\ub354\uad70.";
            }
            if (Npc* guard = Person(2))
            {
                guard->line =
                    L"\ub2f9\uc2e0\uc774 \ud37c\ub728\ub9b0 \uae30\ub85d \ub54c\ubb38\uc5d0 \uc7a5\ud130\uac00 \uc220\ub801\uc774\uc624. \uc99d\uc5b8\uc740 \ub4e3\uaca0\uc9c0\ub9cc \uc9c8\uc11c\ub3c4 \uc9c0\ucf1c\uc57c \ud558\uc624.";
            }
            ReactToPlayer(
                L"\uc7a5\ubd80 \uacf5\uac1c \u2192 \ub3c4\uc724\uc740 \uc7a5\ud130\uc5d0\uc11c \uac00\uc871\ub4e4\uc758 \uc99d\uc5b8\uc744 \uae30\ub2e4\ub9ac\uace0 \uc138\ub77c\ud2b8\ub294 \uc8fc\ubcc0\uc744 \uc21c\ucc30\ud55c\ub2e4.");
        }
        else if (choice == RecordChoice::Authority)
        {
            trust[0] = Bounded(trust[0] + 15, -100, 100);
            trust[1] = Bounded(trust[1] - 8, -100, 100);
            if (Npc* guard = Person(2))
            {
                guard->line =
                    L"\uae30\ub85d\uc740 \ub0b4\uac00 \ubcf4\uad00\ud558\uaca0\uc18c. \ud604\uc7a5\uc740 \ud1b5\uc81c\ud558\ub418 \ub2f9\uc2e0\uc774 \uc4f8 \uc6b0\ud68c\ub85c\ub294 \ub0a8\uaca8 \ub450\uaca0\uc18c.";
            }
            if (Npc* clerk = Person(1))
            {
                clerk->line =
                    L"\uad00\uccad\uc5d0 \ub118\uacbc\uad6c\ub098. \uc870\uc0ac\ub294 \uc870\uc6a9\ud574\uc84c\uc9c0\ub9cc, \uac00\uc871\ub4e4\uc740 \uadf8 \uc774\ub984\uc744 \ubabb \ub4e3\uac8c \ub410\uc5b4.";
            }
            ReactToPlayer(
                L"\uad00\uccad\uc5d0 \uc7a5\ubd80\ub97c \ub118\uae40 \u2192 \uc138\ub77c\ud2b8\uac00 \ubc30\uc218\ub85c \uc785\uad6c\ub97c \uc9c0\ud0a8\ub2e4. \uc8fc\ubbfc\uc740 \uc606\uae38\uc744 \uc4f8 \uc218 \uc788\ub2e4.");
        }
        else
        {
            trust[3] = Bounded(trust[3] + 12, -100, 100);
            trust[1] = Bounded(trust[1] - 12, -100, 100);
            if (Npc* broker = Person(3))
            {
                broker->line =
                    L"\ub2f9\uc2e0\uc5d0\uac8c \uac12\uc744 \uce58\ub800\uc9c0. \uc774\uc81c \ubd80\ub450\uc758 \uad6c\ub9e4\uc790\ub97c \ub9cc\ub098\uc57c\uaca0\uc5b4. \uc0ac\ubcf8\uc740 \ub2f9\uc2e0 \ucc45\uc784\uc774\uc57c.";
            }
            ReactToPlayer(
                L"\uc7a5\ubd80 \ud310\ub9e4 \u2192 40\ub0e5\uc744 \ubc1b\uace0 \uc774\uc548\uc774 \ubd80\ub450\ub85c \uac04\ub2e4. \uc8fc\ubbfc\ub4e4\uc740 \uae30\ub85d\uc744 \ub4e3\uc9c0 \ubabb\ud55c\ub2e4.");
        }
        if (Npc* haram = Person(4))
        {
            haram->line =
                choice == RecordChoice::Public
                    ? L"\ub3c4\ud558\ub97c \ubd24\ub2e4\ub294 \uc0ac\ub78c\uc774 \ub3c4\uc724\uc744 \ucc3e\uc544\uc654\ub300. \uc6b0\ub9ac \uc9d1\uc5d4 \uc5b4\uba38\ub2c8\uac00 \uc57d\uc744 \uc5b4\ub514 \uc228\uacbc\ub0d0\ub294 \uc0ac\ub78c\uc774 \uc654\uace0. \uc7a5\ubd80\uc5d0 \uc801\ud78c \uac8c \ub2e4 \uac19\uc740 \ub73b\uc740 \uc544\ub2cc\ub370."
                : choice == RecordChoice::Authority
                    ? L"\uc5b4\uba38\ub2c8 \uc774\ub984\uc740 \uc7a5\ud130\uc5d0 \uc548 \ubd99\uc5c8\uc5b4. \ud55c\uc228 \ub3cc\ub838\ub294\ub370, \uad00\uccad\uc5d0\uc11c \ub530\ub85c \ubd80\ub97c\uae4c \ubd10 \uc5b4\uba38\ub2c8\uac00 \uc800\ub141\uc5d0\ub3c4 \ubb38\uc18c\ub9ac\ub97c \ub4e3\uace0 \uc788\uc5b4."
                    : L"\uc7a5\ud130\uc5d0\uc120 \uc870\uc6a9\ud574. \uadf8\ub7f0\ub370 \ubd80\ub450 \uc0c1\ud68c\uac00 \ubcf4\uc99d\uc778 \uc9d1\uc744 \ucc3e\uae30 \uc2dc\uc791\ud558\uba74, \uc6b0\ub9ac \uc5b4\uba38\ub2c8\ub3c4 \uc57d\uac12\uc744 \ub0b4\ub193\uc73c\ub77c\uace0 \ubd88\ub824 \uac00\uaca0\uc9c0.";
        }
    }

    void World::Initialize()
    {
        level.Scene().DestroyChildren(level.NpcRoot());
        if (worldRoot)
        {
            level.Scene().Destroy(worldRoot);
        }
        worldRoot = level.Scene().Create(level.Scene().Root().Id(), "Harbor").Id();
        minutes = 360;
        logTime = gossipTime = 0;
        statisticsTime = 0;
        villageStatistics = {};
        trust.fill(0);
        history.clear();
        gateOpen = published = controlled = repaired = copied = ledgerWet = false;
        flood = 0;
        hideJob = HideJob::Offered;
        drainReportedAt = minutes;
        briefed = drainInspected = recoveredLedger = recoveredKey = returned = dealSettled = false;
        EndDialogue();
        EndTrade();
        recordChoice = RecordChoice::Undecided;
        ledgerAccountsHeard.reset();
        trailClues = 0;
        trailNotice = TrailNotice::None;
        trailAftermathStep = 0;
        aftermathResidents.fill(InvalidActorId);
        gingilParcel = GingilParcel::Waiting;
        gingilKeeper = InvalidActorId;
        questStep = TakeHideJob;
        consequence.clear();
        random.seed(level.seed ^ 0x48415242u);

        struct SiteDefinition
        {
            const wchar_t* label;
            Position p;
            const char* model;
        };

        const SiteDefinition definitions[] = {
            {L"\ubb34\ub108\uc9c4 \ubc30\uc218\ub85c", WorldLayout::Town(23.5f, 12.5f), "drain"},
            {L"\uc61b \uc218\ubb38", WorldLayout::Town(23.5f, 24.5f), "sluice"},
            {L"\uc870\ud569 \uc0ac\ubb34\uc18c \u00b7 \uc7a5\ud130", WorldLayout::VillageSpawn(), "notice"},
            {L"\ud3d0\uc120 \ubd80\ub450", WorldLayout::Town(28.5f, 17.5f), "wreck"},
            {WorldLayout::VillageName(1), WorldLayout::HunterCamp(), "notice"},
            {WorldLayout::VillageName(2), WorldLayout::Waystation(), "notice"},
            {WorldLayout::VillageName(3), WorldLayout::OldShrine(), "notice"},
            {L"\ubd89\uc740\uace8 \uc57c\uc601\uc9c0 \u00b7 \uc704\ud5d8",
             WorldLayout::RaiderCamp(),
             "bandit_sign"},
            {WorldLayout::VillageName(4), WorldLayout::VillageCenter(4), "notice"},
            {L"\ud070\uae38 \uc0ac\ub0e5\ud130", WorldLayout::OpeningHunt(), "notice"}};
        for (int i = 0; i < int(sites.size()); ++i)
        {
            Landmark& node = level.Scene().Create<Landmark>(worldRoot, "HarborSite", ActorKind::Prop);
            node.SetWorldPosition(Reachable(definitions[i].p));
            node.label = definitions[i].label;
            node.site = i;
            node.model = definitions[i].model;
            node.drawable = true;
            node.shadowWidth = 65;
            sites[i] = node.Id();
        }
        Landmark& parcel = level.Scene().Create<Landmark>(worldRoot, "GingilMedicineParcel", ActorKind::Prop);
        gingilParcelSite = parcel.Id();
        parcel.site = -1;
        parcel.drawable = true;
        parcel.shadowWidth = 24;
        RefreshGingilParcel();
        Landmark& aftermath = level.Scene().Create<Landmark>(worldRoot, "LedgerAftermath", ActorKind::Prop);
        ledgerAftermathSite = aftermath.Id();
        aftermath.site = -1;
        aftermath.drawable = true;
        aftermath.model = "notice";
        aftermath.shadowWidth = 30;
        aftermath.SetVisible(false);
        for (int i = 0; i < 2; ++i)
        {
            Actor& item = level.Scene().Create(worldRoot, i ? "SluiceKey" : "MissingLedger", ActorKind::Prop);
            item.SetWorldPosition(Site(0));
            item.model = i ? "key" : "ledger";
            item.SetVisible(false);
            item.drawable = true;
            item.shadowWidth = 15;
            if (i)
            {
                key = item.Id();
                item.SetLocalPosition({Site(0).x, Site(0).y + .3f, 0});
            }
            else
            {
                ledger = item.Id();
            }
        }
        Actor& cordon = level.Scene().Create(worldRoot, "DrainCordon", ActorKind::Prop);
        barrier = cordon.Id();
        cordon.SetWorldPosition(Reachable(WorldLayout::Town(22.5f, 12.5f)));
        cordon.model = "prop3";
        cordon.SetVisible(false);
        cordon.drawable = true;
        cordon.shadowWidth = 40;

        struct Definition
        {
            const wchar_t* name;
            Job job;
            int faction;
            Position p;
            const wchar_t* line;
        };

        const Definition people[] = {
            {L"\ubbf8\ub77c \ubca4",
             Job::Engineer,
             2,
             {12, 10, 0},
             L"\ubb3c\uc774 \ube60\uc84c\ub2e4\uace0 \ub05d\ub09c \uac8c \uc544\ub2c8\uc57c. \uba3c\uc800 \ubc30\uc218\ub85c\ubd80\ud130 \ubd10\uc57c\uaca0\uc5b4."},
            {L"\ub3c4\uc724 \ub80c",
             Job::Clerk,
             1,
             {11, 13, 0},
             L"\uc5f4\ub450 \ud574 \uc804 \uba85\ubd80\ub77c\ub2c8\u2026 \ub0b4 \ub3d9\uc0dd \uc774\ub984\ub3c4 \uc788\uc744\uae4c. \uc870\ud569 \uc0ac\ub78c\ub4e4\ubd80\ud130 \ub2e4\uce58\uac8c \ud560 \uc21c \uc5c6\uc9c0."},
            {L"\uc138\ub77c\ud2b8 \uacbd",
             Job::Guard,
             0,
             {14, 6, 0},
             L"\uc18c\ubb38\ub9cc\uc73c\ub85c \ud56d\uad6c\ub97c \ub4a4\uc9d1\uc744 \uc21c \uc5c6\uc18c. \uae30\ub85d\uc744 \uba3c\uc800 \ud655\uc778\ud558\uaca0\uc18c."},
            {L"\uc774\uc548 \ub178\uc744",
             Job::Broker,
             3,
             {16, 9, 0},
             L"\ubb3c\uac74\ub3c4 \uc18c\ubb38\ub3c4 \uc784\uc790\uac00 \ub530\ub85c \uc788\uc9c0. \uac12\uc744 \ub9de\ucd94\uba74 \uc11c\ub85c \ub35c \uace4\ub780\ud574\uc838."},
            {L"\ud558\ub78c",
             Job::Apprentice,
             2,
             {16, 12, 0},
             L"\uc6b0\ub9ac \uace8\ubaa9\uc5d4 \uc544\uc9c1 \ubb3c\uc774 \ucc28 \uc788\uc5b4. \uc61b \uc218\ubb38\uc744 \uc5f4 \uc218\ub9cc \uc788\ub2e4\uba74\u2026"},
            {L"\uc194\uac1c",
             Job::Hunter,
             1,
             {8, 14, 0},
             L"\uac00\uc8fd\uc774 \uc788\uc5b4\uc57c \uc300\uc744 \uc0ac\uc9c0. \uc232\uc5d0\uc11c \ub3cc\uc544\uc624\uba74 \uc7a5\ud130\uc5d0 \ub4e4\ub97c \uac70\uc57c."},
            {L"\uc5f0\ub450",
             Job::Hunter,
             2,
             {15, 16, 0},
             L"\uc624\ub298\uc740 \ubb34\ub9ac\ud558\uc9c0 \uc54a\uc73c\ub824\uace0. \ub2e4\uce58\uba74 \uc9d1\uc5d0 \uae30\ub2e4\ub9ac\ub294 \uc0ac\ub78c\uc774 \ub354 \ud798\ub4e4\uc5b4."},
            {L"\uba39\uc1e0",
             Job::Raider,
             3,
             {20, 17, 0},
             L"\ub0b4 \ubc30\ubd80\ud130 \ucc44\uc6cc\uc57c\uc9c0. \ub0a8\uc758 \uc8fc\uba38\ub2c8 \uc0ac\uc815\uae4c\uc9c0 \ubd10 \uc904 \uc5ec\uc720\ub294 \uc5c6\uc5b4."},
            {L"\ud751\ube44",
             Job::Raider,
             3,
             {21, 21, 0},
             L"\uce7c\uc744 \uaebc\ub0b4\uae30 \uc804\uc5d0 \uac12\ubd80\ud130 \ubd88\ub7ec \ubd10. \uc11c\ub85c \uc0b4\uc544 \ub3cc\uc544\uac00\uba74 \uc88b\uc796\uc544."},
            {L"\uc7a5\uc528",
             Job::Merchant,
             1,
             {12, 9, 0},
             L"\uac00\uc8fd\uc740 \ub0b4\uac00 \uc0ac\uc9c0. \ub2e4 \ud314\uc558\uc73c\uba74 \uc57d\ub3c4 \uc880 \ucc59\uaca8 \uac00."},
            {L"\uc21c\ub355",
             Job::Merchant,
             2,
             {14, 9, 0},
             L"\uc0c1\ucc98\ub97c \ub36e\uc5b4 \ub450\uba74 \ub367\ub098. \uc57d \ud55c \ubcd1\uc5d0 \uc5ec\ub35f \ub0e5\uc774\uc57c."},
            {L"\uc724 \uc11c\uc0dd",
             Job::Scholar,
             2,
             {11, 7, 0},
             L"\uae30\ub85d\uc744 \uc77d\ub294 \uc77c\uacfc \uc9c4\uc2e4\uc744 \uc544\ub294 \uc77c\uc740 \ub2e4\ub974\ub354\uad70. \uc624\ub298\ub3c4 \ubc30\uc6cc\uc57c\uc9c0."},
            {L"\uc8fc\ubaa8",
             Job::Resident,
             2,
             {16, 10, 0},
             L"\uad6d \ud55c \uadf8\ub987 \uba39\uace0 \uac00. \uae09\ud55c \ub9c8\uc74c\uc73c\ub85c \uce7c\ubd80\ud130 \ube7c\uc9c4 \ub9d0\uace0."},
            {L"\ub3c4\uacf5",
             Job::Resident,
             1,
             {9, 9, 0},
             L"\ubd80\ub450\uac00 \uc7a0\uae30\uba74 \uadf8\ub987\ub3c4 \ubabb \ub0b4\ub2e4 \ud314\uc544. \ubb3c\uae38\uc774 \uc880 \ub6ab\ub824\uc57c \ud560 \ud150\ub370."},
            {L"\ubc15 \uc218\ub9ac\uacf5",
             Job::Engineer,
             1,
             {15, 15, 0},
             L"\uc218\ubb38\uc744 \uc5f4\uba74 \uace8\ubaa9\uc740 \uc0b4\uaca0\uc9c0. \ub300\uc2e0 \uc544\ub798 \uae30\ub85d \ubcf4\uad00\uc18c\ub294 \uc816\uc744 \uac70\uc57c."},
            {L"\uac15 \uc21c\ub77c\uafbc",
             Job::Guard,
             0,
             {14, 15, 0},
             L"\uc7a5\ud130\uc5d0\uc120 \uce7c \ub0b4\ub824\ub193\uc73c\uc2dc\uc624. \uc2f8\uc6c0\uc774 \ub098\uba74 \uac00\ub9cc\uc788\uc744 \uc21c \uc5c6\uc18c."},
            {L"\uc9c4 \ubc43\uc0ac\uacf5",
             Job::Hunter,
             1,
             {17, 19, 0},
             L"\ubc30\uac00 \ubabb \ub728\ub2c8 \uc232\uc774\ub77c\ub3c4 \uac00\uc57c\uc9c0. \ubc8c\uc5b4 \uc628 \uac74 \uc5ec\uae30\uc11c \ubc14\uafd4."},
            {L"\uc6b0 \uc0c1\uc778",
             Job::Merchant,
             3,
             {13, 15, 0},
             L"\uac12\uc740 \uc0ac\uc815\uc5d0 \ub530\ub77c \ub2ec\ub77c\uc838. \ubbff\uc744 \ub9cc\ud55c \uc190\ub2d8\ud55c\ud150 \uc870\uae08 \uae4e\uc544 \uc8fc\uace0."}};
        std::array<int, WorldLayout::VillageCount> residentSlots{};
        const int civilianLooks[] = {0, 1, 2, 3, 4, 5, 6, 9, 10, 11, 12, 13, 14, 15, 16, 17};
        for (int i = 0; i < WorldLayout::VillageCount * WorldLayout::NpcsPerVillage; ++i)
        {
            int village = 0;
            if (i < WorldLayout::NpcAppearanceCount)
            {
                village = i == 7 || i == 8 ? 4 : i == 5 || i == 6 || i == 16 ? 1 : 0;
            }
            else
            {
                while (residentSlots[village] >= WorldLayout::NpcsPerVillage)
                {
                    ++village;
                }
            }
            int slot = residentSlots[village]++;
            bool courier = slot >= WorldLayout::NpcsPerVillage - 2;
            int appearance = i < WorldLayout::NpcAppearanceCount ? i
                             : courier                           ? (slot % 2 ? 17 : 9)
                                                                 : civilianLooks[slot % 16];
            const auto& source = people[appearance];
            Npc& npc = level.Scene().Create<Npc>(level.NpcRoot(), "HarborResident", ActorKind::Npc);
            npc.name = i < WorldLayout::NpcAppearanceCount
                           ? source.name
                           : std::wstring(WorldLayout::VillageName(village)) + L" " + source.name + L" " +
                                 std::to_wstring(slot + 1);
            const int aftermathResident = slot - FirstAftermathResidentSlot;
            if (village == AftermathVillage && aftermathResident >= 0 &&
                aftermathResident < int(aftermathResidents.size()))
            {
                aftermathResidents[aftermathResident] = npc.Id();
                npc.name = aftermathResident == 0 ? AftermathFor(TrailNotice::Names, 0).speaker
                                                  : AftermathFor(TrailNotice::Route, 0).speaker;
            }
            if (village == GingilVillage && slot == GingilKeeperSlot)
            {
                gingilKeeper = npc.Id();
                npc.name = GingilKeeperName;
            }
            npc.line = source.line;
            if (i >= WorldLayout::NpcAppearanceCount)
            {
                npc.line =
                    courier
                        ? L"\uc7a5\ud130\ub97c \uc624\uac00\uba70 \ubb3c\uac74\ub3c4 \ud314\uace0 \uc0ac\ub78c\ub4e4 \uc18c\uc2dd\ub3c4 \ub4e3\uace0 \uc788\uc5b4."
                        : L"\uba39\uace0\uc0b4\ub824\uba74 \uc7a5\ud130\uc5d0\ub3c4 \ub098\uac00\uace0 \uc9d1\uc548\uc77c\ub3c4 \ub3cc\ubd10\uc57c\uc9c0.";
            }
            npc.job = source.job;
            npc.faction = source.faction;
            npc.appearance = appearance;
            npc.homeVillage = village;
            npc.courier = courier;
            npc.travelVillage = WorldLayout::VillageNeighbour(village);
            npc.courierWait = 3 + float(slot % 3);
            Position c = WorldLayout::VillageCenter(village);
            Position home = {c.x - 12 + float(slot % 5) * 6, c.y - 12 + float(slot / 5) * 6, 0};
            if (npc.Id() == gingilKeeper)
            {
                home.x = c.x - 8;
            }
            if (i < 5)
            {
                home = WorldLayout::Town(source.p.x, source.p.y);
            }
            npc.home = Reachable(home);
            Position initial = npc.home;
            if (npc.job == Job::Raider)
            {
                Position camp = WorldLayout::RaiderCamp();
                initial = Reachable({camp.x + (i == 7 ? -4.0f : 5.0f), camp.y - 3, 0});
                npc.home = initial;
            }
            npc.SetWorldPosition(initial);
            npc.destination = initial;
            npc.lastLedger = Site(0);
            npc.variant = i;
            npc.drawable = true;
            npc.model = "citizen" + std::to_string(appearance) + "_idle";
            npc.shadowWidth = 30;
            npc.shadowHeight = 62;
            npc.visualHeight = CharacterPresentation::NpcVisualHeight(appearance);
            npc.coins = IsMerchant(npc) ? 180 : 25 + slot * 2;
            if (i < 5 && !IsMerchant(npc))
            {
                npc.coins = 60;
            }
            npc.maxHealth = npc.job == Job::Guard ? 160 : 100;
            npc.health = npc.maxHealth;
            npc.thinkTime = float(i % 20) * .09f;
            npc.scheduled = i >= 5;
            npc.wealthWeight = npc.job == Job::Hunter || IsMerchant(npc) ? 1.6f : .8f;
            npc.enlightenmentWeight = npc.job == Job::Scholar ? 2.5f : .3f;
            npc.raidWeight = npc.job == Job::Raider ? 1.8f : 0;
            npc.raidCooldown = npc.job == Job::Raider ? 35 + float(i - 7) * 20 : 0;
            Actor& status = level.Scene().Create(npc.Id(), "NpcHealth", ActorKind::Effect);
            status.pass = ScenePass::Effects;
            status.variant = int(ActorEffect::NpcStatus);
            status.drawable = true;
        }
        Event(
            L"\ube44 \uac20 \uc544\uce68, \ubb34\uc5f0\ud56d\uc5d0 \ub2ff\uc558\ub2e4. \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0 \uac00\uc8fd\uc744 \uad6c\ud55c\ub2e4\ub294 \uc77c\uac10\uc774 \ubd99\uc5b4 \uc788\ub2e4.");
    }

    void World::Observe(Npc& npc)
    {
        if (!drainInspected)
        {
            return;
        }

        for (ActorId artifact : {ledger, key})
        {
            const Actor& item = level.Scene().Get(artifact);
            if (Distance(npc.WorldPosition(), item.WorldPosition()) < 4 &&
                level.ClearLine(npc.WorldPosition(), item.WorldPosition()))
            {
                npc.knowledge |= artifact == ledger ? Knowledge::Ledger : Knowledge::Key;
                if (artifact == ledger)
                {
                    npc.lastLedger = item.WorldPosition();
                    npc.knownLedgerHolder = Holder(ledger);
                    npc.searchedLedger = false;
                }
            }
        }
    }

    void World::Think(Npc& npc, const std::vector<Npc*>& npcs, const std::vector<Level::Enemy*>& beasts)
    {
        Perf::Scope scope(Perf::Cpu::NpcThink);
        Perf::Count(Perf::Counter::NpcDecisions);
        Observe(npc);
        auto set = [&](Action action, const Position& destination, ActorId target = InvalidActorId)
        {
            if (npc.action != action)
            {
                npc.actionTime = 0;
                npc.raidHits = 0;
                if (action == Action::Raid)
                {
                    npc.raidWindow = 6;
                    npc.raidCooldown = 90 + float(npc.variant % 3) * 15;
                }
            }
            npc.action = action;
            npc.destination = destination;
            npc.target = target;
        };
        if (npc.action == Action::Raid)
        {
            const Actor* target = level.Scene().Find(npc.target);
            if (target && CanEngage(npc, Action::Raid, *target))
            {
                set(Action::Raid, target->WorldPosition(), target->Id());
            }
            else
            {
                Retreat(npc);
            }
        }
        else if (npc.health < npc.maxHealth * .4f && npc.food > 0)
        {
            set(Action::Rest, npc.home);
        }
        else if (npc.action == Action::Return && Distance(npc.WorldPosition(), npc.home) > .8f)
        {
            set(Action::Return, npc.home);
        }
        else if (npc.threatTime > 0)
        {
            const Actor* threat = level.Scene().Find(npc.threat);
            const Action response =
                threat && threat->Kind() == ActorKind::Enemy ? Action::Hunt : Action::Defend;
            if (threat && CanEngage(npc, response, *threat))
            {
                set(response, threat->WorldPosition(), threat->Id());
            }
            else
            {
                set(Action::Return, npc.home);
            }
        }
        else if (npc.variant < 5)
        {
            // Story destinations are unlocked by player actions, not an elapsed-time schedule.
            if (npc.variant == 4 && returned)
            {
                const bool makingRounds = std::fmod(minutes - 360.0, 40.0) < 27.0;
                set(makingRounds ? Action::Study : Action::Rest,
                    makingRounds ? level.Scene().Get(ledgerAftermathSite).WorldPosition() : npc.home);
            }
            else if (!briefed && npc.variant == 0 && hideJob == HideJob::Delivered)
            {
                set(Action::Investigate, Site(0));
            }
            else if (!briefed || (gateOpen && (npc.variant == 0 || npc.variant == 4)))
            {
                set(Action::Rest, npc.home);
            }
            else if (npc.variant == 0)
            {
                bool delegated = Holder(key) == npc.Id() && !gateOpen;
                set(delegated || !repaired ? Action::Investigate : Action::Study,
                    delegated ? Site(1) : Site(0));
            }
            else if (npc.variant == 1)
            {
                set(Action::Study,
                    recordChoice == RecordChoice::Public ? Reachable(WorldLayout::Town(11.5f, 14.5f))
                                                         : npc.home);
            }
            else if (npc.variant == 2)
            {
                Position post =
                    recordChoice == RecordChoice::Authority ? Site(0)
                    : recordChoice == RecordChoice::Public
                        ? Reachable(WorldLayout::Town(15.5f + std::sin(float(minutes) * .12f) * 2,
                                                      13.5f + std::cos(float(minutes) * .12f) * 2))
                    : copied ? Reachable(WorldLayout::Town(13.5f, 10.5f))
                             : npc.home;
                set(recordChoice == RecordChoice::Authority && !controlled ? Action::Investigate
                                                                           : Action::Patrol,
                    post);
            }
            else if (npc.variant == 3)
            {
                set(recordChoice == RecordChoice::Sold && !dealSettled ? Action::Investigate : Action::Trade,
                    recordChoice == RecordChoice::Sold ? Site(3)
                    : copied                           ? Reachable(WorldLayout::Town(16.5f, 12.5f))
                                                       : npc.home);
            }
            else
            {
                bool delegated = Holder(key) == npc.Id() && !gateOpen;
                set(delegated ? Action::Investigate : Action::Study, delegated ? Site(1) : npc.home);
            }
        }
        else if (Holder(key) == npc.Id() && !gateOpen &&
                 (npc.knowledge & Knowledge::Plans || npc.job == Job::Engineer))
        {
            set(Action::Investigate, Site(1));
        }
        else if (npc.courier)
        {
            Position destination = WorldLayout::VillageMarket(npc.travelVillage);
            if (Distance(npc.WorldPosition(), destination) < 1.2f)
            {
                if (npc.courierWait > 0)
                {
                    set(Action::Trade, destination);
                }
                else
                {
                    npc.travelVillage = npc.travelVillage == npc.homeVillage
                                            ? WorldLayout::VillageNeighbour(npc.homeVillage)
                                            : npc.homeVillage;
                    npc.courierWait = 4;
                    Perf::Count(Perf::Counter::CourierDepartures);
                    set(Action::Travel, WorldLayout::VillageMarket(npc.travelVillage));
                }
            }
            else
            {
                set(Action::Travel, destination);
            }
        }
        else if (IsMerchant(npc))
        {
            Position stall = WorldLayout::VillageMarket(npc.homeVillage);
            stall.x += float(npc.variant % 5 - 2) * 1.7f;
            stall.y += float((npc.variant / 5) % 5 - 2) * 1.7f;
            set(Action::Trade, Reachable(stall));
        }
        else if (npc.job == Job::Guard)
        {
            set(Action::Patrol,
                Reachable({npc.home.x + std::sin(float(minutes) * .08f) * 2,
                           npc.home.y + std::cos(float(minutes) * .08f) * 2,
                           0}));
        }
        else
        {
            Npc* victim = nullptr;
            Level::Enemy* prey = nullptr;
            Npc* merchant = nullptr;
            float victimDistance = 7, preyDistance = 9, merchantDistance = 1000;
            for (Npc* candidate : npcs)
            {
                if (candidate == &npc || candidate->health <= 0)
                {
                    continue;
                }
                float d = Distance(npc.WorldPosition(), candidate->WorldPosition());
                if (npc.job != Job::Raider && IsMerchant(*candidate) && d < merchantDistance &&
                    WorldLayout::InVillage(candidate->WorldPosition()))
                {
                    merchant = candidate;
                    merchantDistance = d;
                }
                if (npc.job == Job::Raider && d < victimDistance &&
                    CanEngage(npc, Action::Raid, *candidate) &&
                    level.ClearLine(npc.WorldPosition(), candidate->WorldPosition()))
                {
                    victim = candidate;
                    victimDistance = d;
                }
            }
            if (npc.job == Job::Hunter)
            {
                for (Level::Enemy* candidate : beasts)
                {
                    float d = Distance(npc.WorldPosition(), candidate->WorldPosition());
                    if (d < preyDistance && CanEngage(npc, Action::Hunt, *candidate) &&
                        level.ClearLine(npc.WorldPosition(), candidate->WorldPosition()))
                    {
                        prey = candidate;
                        preyDistance = d;
                    }
                }
            }
            bool raidPlayer =
                Distance(npc.WorldPosition(), level.Player().WorldPosition()) < victimDistance &&
                CanEngage(npc, Action::Raid, level.Player()) &&
                level.ClearLine(npc.WorldPosition(), level.Player().WorldPosition());
            float rest = npc.food > 0 ? npc.healthWeight * (1 - float(npc.health) / npc.maxHealth) * 5 : 0;
            float trade = npc.job != Job::Raider && npc.hides > 0 && merchant ? npc.wealthWeight * 2.5f : 0;
            bool needsFood = npc.health < npc.maxHealth / 2 && npc.food == 0 && npc.coins >= 8 && merchant &&
                             merchant->food > 0;
            if (needsFood)
            {
                trade = 10;
            }
            float raid = raidPlayer ? npc.raidWeight * (1 + (std::min)(level.stats.coins, 100) / 100.0f)
                         : victim   ? npc.raidWeight * (1 + (std::min)(victim->coins, 100) / 100.0f)
                                    : 0;
            float study = npc.enlightenmentWeight;
            float hunt = prey ? npc.wealthWeight * 1.5f : 0;
            if (rest > (std::max)({trade, raid, study, hunt}))
            {
                set(Action::Rest, npc.home);
            }
            else if (raid > (std::max)({trade, study, hunt}) && (victim || raidPlayer))
            {
                set(Action::Raid,
                    raidPlayer ? level.Player().WorldPosition() : victim->WorldPosition(),
                    raidPlayer ? level.Player().Id() : victim->Id());
            }
            else if (trade >= (std::max)(study, hunt) && trade > 0)
            {
                set(Action::Trade, merchant->WorldPosition(), merchant->Id());
            }
            else if (hunt > study && prey)
            {
                set(Action::Hunt, prey->WorldPosition(), prey->Id());
            }
            else if (npc.job == Job::Hunter || npc.job == Job::Raider)
            {
                if (Distance(npc.WorldPosition(), npc.destination) < 1 || npc.action != Action::Patrol)
                {
                    Position center = npc.job == Job::Raider ? WorldLayout::RaiderCamp()
                                                             : WorldLayout::VillageCenter(npc.homeVillage);
                    int radius = npc.job == Job::Raider ? 13 : 35;
                    Position destination =
                        Reachable({center.x + float(int(random() % (radius * 2 + 1)) - radius),
                                   center.y + float(int(random() % (radius * 2 + 1)) - radius),
                                   0});
                    if (WorldLayout::InVillage(destination))
                    {
                        destination = Reachable(center);
                    }
                    set(Action::Patrol, destination);
                }
                else
                {
                    set(Action::Patrol, npc.destination);
                }
            }
            else
            {
                const float routine = std::fmod(float(minutes) + float(npc.variant * 7 % 34), 34.0f);
                const bool visitingMarket = routine < 14.0f;
                Position meeting = WorldLayout::VillageMarket(npc.homeVillage);
                meeting.x += float(npc.variant % 5 - 2) * 1.5f;
                meeting.y += float((npc.variant / 5) % 5 - 2) * 1.5f;
                set(npc.job == Job::Scholar ? Action::Study
                    : visitingMarket        ? Action::Trade
                                            : Action::Rest,
                    visitingMarket ? Reachable(meeting) : npc.home);
            }
        }
        if (Distance(npc.WorldPosition(), npc.destination) > .5f)
        {
            bool reusable = npc.waypoint < npc.path.size() &&
                            Distance(npc.pathDestination, npc.destination) < 1.2f &&
                            npc.pathRevision == level.Scene().CollisionRevision();
            if (reusable)
            {
                Perf::Count(Perf::Counter::NpcPathReuse);
            }
            else
            {
                npc.path = level.FindPath(npc.WorldPosition(), npc.destination);
                npc.waypoint = 0;
                npc.pathRevision = level.Scene().CollisionRevision();
                npc.pathDestination = npc.destination;
                if (npc.path.empty())
                {
                    Perf::Count(Perf::Counter::NpcPathFailures);
                    npc.destination = Reachable(npc.destination);
                    npc.path = level.FindPath(npc.WorldPosition(), npc.destination);
                    npc.pathDestination = npc.destination;
                }
            }
        }
        else
        {
            npc.path.clear();
            npc.waypoint = 0;
        }
    }

    bool World::RaidAllowed(const Npc& attacker, const Actor& target) const
    {
        const auto* victim = dynamic_cast<const Npc*>(&target);
        bool allowed = attacker.job == Job::Raider &&
                       (attacker.action == Action::Raid ? attacker.raidWindow > 0 && attacker.raidHits < 2
                                                        : attacker.raidCooldown <= 0) &&
                       attacker.health > attacker.maxHealth * .65f &&
                       !WorldLayout::InVillage(attacker.WorldPosition()) &&
                       !WorldLayout::InVillage(target.WorldPosition()) &&
                       Distance(attacker.WorldPosition(), WorldLayout::RaiderCamp()) <=
                           WorldLayout::RaiderTerritoryRadius &&
                       Distance(target.WorldPosition(), WorldLayout::RaiderCamp()) <=
                           WorldLayout::RaiderTerritoryRadius &&
                       (victim ? victim->variant >= 5 && victim->job != Job::Guard &&
                                     victim->job != Job::Raider && victim->health > 0 && victim->coins >= 15
                               : target.Id() == level.Player().Id() && level.stats.coins >= 15);
        if (!allowed && attacker.job == Job::Raider)
        {
            Perf::Count(Perf::Counter::RaidAttemptsBlocked);
        }
        return allowed;
    }

    bool World::CanEngage(const Npc& npc, Action action, const Actor& target) const
    {
        const Position from = npc.WorldPosition(), to = target.WorldPosition();
        if (!target.IsActive() || !target.IsVisible() || target.Id() == npc.Id() ||
            Distance(from, to) >= (action == Action::Hunt ? 9.0f : 8.0f))
        {
            return false;
        }
        if (action == Action::Raid)
        {
            return RaidAllowed(npc, target);
        }
        if (npc.job == Job::Raider &&
            (WorldLayout::InVillage(to) ||
             Distance(from, WorldLayout::RaiderCamp()) > WorldLayout::RaiderTerritoryRadius ||
             Distance(to, WorldLayout::RaiderCamp()) > WorldLayout::RaiderTerritoryRadius))
        {
            return false;
        }
        if (action == Action::Hunt)
        {
            const auto* beast = dynamic_cast<const Level::Enemy*>(&target);
            return beast && beast->health > 0 &&
                   (npc.job == Job::Hunter || npc.job == Job::Guard || npc.job == Job::Raider);
        }
        const auto* person = dynamic_cast<const Npc*>(&target);
        return action == Action::Defend && npc.threatTime > 0 && npc.threat == target.Id() &&
               (person ? person->health > 0 && person->variant >= 5 : target.Id() == level.Player().Id());
    }

    void World::Retreat(Npc& npc)
    {
        npc.action = Action::Return;
        npc.actionTime = 0;
        npc.raidWindow = 0;
        npc.threatTime = 0;
        npc.target = InvalidActorId;
        npc.destination = npc.home;
        npc.path.clear();
        npc.waypoint = 0;
        npc.thinkTime = 0;
    }

    bool World::BeginNpcAttack(Npc& npc, Actor& target)
    {
        const Position from = npc.WorldPosition(), to = target.WorldPosition();
        const float dx = to.x - from.x, dy = to.y - from.y;
        const float distance = std::hypot(dx, dy);
        if (distance > CharacterPresentation::NpcAttackStartRange || !level.ClearLine(from, to))
        {
            return false;
        }

        npc.attackForward = distance > .001f ? Position{dx / distance, dy / distance, 0} : Position{1, 0, 0};
        npc.visualDirection =
            CharacterPresentation::ScreenDirection((npc.attackForward.x - npc.attackForward.y) * 48,
                                                   (npc.attackForward.x + npc.attackForward.y) * 24);
        npc.mirrorModel = npc.attackForward.x < npc.attackForward.y;
        npc.attackTime = 0;
        npc.moving = false;
        npc.path.clear();
        npc.waypoint = 0;
        CharacterPresentation::SetIdle(npc, "citizen" + std::to_string(npc.appearance) + "_idle");
        if (auto* beast = dynamic_cast<Level::Enemy*>(&target))
        {
            level.BeginEnemyAttack(*beast, npc.Id());
        }
        Perf::Count(Perf::Counter::NpcAttacksStarted);
        return true;
    }

    void World::CancelNpcAttack(Npc& npc)
    {
        if (npc.attackTime >= 0)
        {
            npc.attackTime = -1;
            Perf::Count(Perf::Counter::NpcAttacksCanceled);
        }
    }

    void World::AdvanceNpcAttack(Npc& npc, float dt)
    {
        using namespace CharacterPresentation;
        Perf::Count(Perf::Counter::NpcAttackUpdates);
        const float previous = npc.attackTime;
        if (previous < NpcAttackWindup)
        {
            Actor* target = level.Scene().Find(npc.target);
            if (!target || !CanEngage(npc, npc.action, *target))
            {
                CancelNpcAttack(npc);
                Retreat(npc);
                return;
            }
            if (previous + dt >= NpcAttackWindup)
            {
                const Position from = npc.WorldPosition(), to = target->WorldPosition();
                const float dx = to.x - from.x, dy = to.y - from.y;
                const float distance = std::hypot(dx, dy);
                const bool inFront =
                    distance <= .001f ||
                    (dx * npc.attackForward.x + dy * npc.attackForward.y) / distance >= NpcAttackConeDot;
                Perf::Count(Perf::Counter::NpcAttackImpacts);
                const bool hit = distance <= NpcAttackRange && inFront && level.ClearLine(from, to) &&
                                 ResolveNpcHit(npc, *target);
                Perf::Count(hit ? Perf::Counter::NpcAttackHits : Perf::Counter::NpcAttackMisses);
            }
        }

        npc.attackTime += dt;
        if (npc.attackTime >= NpcAttackDuration)
        {
            npc.attackTime = -1;
            npc.thinkTime = 0;
            if (npc.action == Action::Raid && (npc.raidHits >= 2 || npc.raidWindow <= 0))
            {
                Retreat(npc);
            }
        }
    }

    bool World::ResolveNpcHit(Npc& npc, Actor& target)
    {
        if (auto* beast = dynamic_cast<Level::Enemy*>(&target))
        {
            Perf::Scope combat(Perf::Cpu::NpcCombat);
            Perf::Count(Perf::Counter::NpcCombatHits);
            if (level.DamageEnemy(*beast, 20 + npc.experience / 50, false, npc.Id()))
            {
                npc.hides += 2 + beast->kind;
                ++npc.food;
                npc.experience += 20;
                if (npc.experience % 60 == 0)
                {
                    npc.maxHealth += 5;
                }
            }
            else
            {
                level.BeginEnemyAttack(*beast, npc.Id());
            }
            return true;
        }

        auto* victim = dynamic_cast<Npc*>(&target);
        const bool hit =
            victim ? Hurt(*victim, 13 + npc.experience / 60, npc.Id()) : level.DamagePlayer(14, npc.Id());
        if (!hit || npc.action != Action::Raid)
        {
            return hit;
        }

        constexpr int capacity = (std::numeric_limits<int>::max)();
        int& wallet = victim ? victim->coins : level.stats.coins;
        const bool defeated = victim && victim->health <= 0;
        const int stolen = (std::min)({wallet, defeated ? wallet : 5, capacity - npc.coins});
        wallet -= stolen;
        npc.coins += stolen;
        if (defeated)
        {
            const int hides = (std::min)(victim->hides, capacity - npc.hides);
            npc.hides += hides;
            victim->hides -= hides;
        }
        ++npc.raidHits;
        Perf::Count(Perf::Counter::NpcRaidCoins, stolen);
        return true;
    }

    void World::Witness(ActorId attacker, const Position& where, int affinity, int karma)
    {
        for (Npc* witness : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            if (witness->health <= 0 || witness->Id() == attacker ||
                Distance(witness->WorldPosition(), where) > 6 ||
                !level.ClearLine(witness->WorldPosition(), where))
            {
                continue;
            }
            if (attacker == level.Player().Id())
            {
                witness->affinity = Bounded(witness->affinity + affinity, -100, 100);
                witness->karma = Bounded(witness->karma + karma, -100, 100);
                trust[witness->faction] = Bounded(trust[witness->faction] + affinity / 4, -100, 100);
            }
            if (witness->job == Job::Guard && affinity < 0)
            {
                witness->threat = attacker;
                witness->threatTime = 25;
                witness->thinkTime = 0;
            }
        }
    }

    bool World::Hurt(Npc& victim, int damage, ActorId attacker)
    {
        Perf::Scope scope(Perf::Cpu::NpcCombat);
        const auto* source = dynamic_cast<const Npc*>(level.Scene().Find(attacker));
        if (source && (victim.variant < 5 ||
                       (WorldLayout::InVillage(victim.WorldPosition()) && source->action != Action::Defend)))
        {
            Perf::Count(Perf::Counter::RaidAttemptsBlocked);
            return false;
        }
        if (victim.health <= 0 || damage <= 0)
        {
            return false;
        }
        Perf::Count(Perf::Counter::NpcCombatHits);
        const int appliedDamage = (std::min)(victim.health, damage);
        victim.health = (std::max)(0, victim.health - damage);
        level.ReportHit(victim, appliedDamage, attacker);
        victim.threat = attacker;
        victim.threatTime = 15;
        victim.thinkTime = 0;
        if (attacker == level.Player().Id() || (source && source->action == Action::Raid))
        {
            Witness(attacker, victim.WorldPosition(), -8, -3);
        }
        if (victim.health == 0)
        {
            CancelNpcAttack(victim);
            level.CancelEnemyAttacksTargeting(victim.Id());
            if (attacker == level.Player().Id())
            {
                level.AwardExperience(12);
                ++level.stats.kills;
            }
            Perf::Count(Perf::Counter::NpcDeaths);
            victim.action = Action::Dead;
            victim.path.clear();
            victim.moving = false;
            CharacterPresentation::SetIdle(victim, "corpse");
            for (ActorId artifact : {ledger, key})
            {
                if (Holder(artifact) == victim.Id())
                {
                    Position p = victim.WorldPosition();
                    Transfer(artifact, InvalidActorId);
                    level.Scene().Get(artifact).SetWorldPosition(p);
                }
            }
            Event(
                victim.name +
                    L"\uc774 \uc4f0\ub7ec\uc84c\ub2e4. \ub0a8\uc740 \ubb3c\uac74\uc740 \uadf8 \uc790\ub9ac\uc5d0 \uc788\ub2e4.",
                attacker == level.Player().Id() ||
                    Distance(victim.WorldPosition(), level.Player().WorldPosition()) < 12);
        }
        return true;
    }

    void World::Exchange(Npc& seller, Npc& buyer)
    {
        Perf::Scope scope(Perf::Cpu::NpcTrade);
        if (!IsMerchant(buyer) || buyer.health <= 0 || seller.hides <= 0 ||
            !WorldLayout::ShareMarket(seller.WorldPosition(), buyer.WorldPosition()))
        {
            return;
        }
        const int market = WorldLayout::MarketAt(buyer.WorldPosition());
        const int price = VillageMarketGoods[market].hidePrice;
        const int count = TransferLimit(buyer.coins, seller.hides, price, buyer.hides, seller.coins);
        if (count == 0)
        {
            return;
        }
        const int total = count * price;
        seller.hides -= count;
        buyer.hides += count;
        seller.coins += total;
        buyer.coins -= total;
        Perf::Count(Perf::Counter::NpcTrades);
    }

    void World::Disclose(Npc* speaker)
    {
        if (published)
        {
            return;
        }
        published = true;
        // Only witnesses at the market hear this; distant villages require a travelling witness.
        Position origin = speaker ? speaker->WorldPosition() : Site(2);
        for (Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            if (npc->health > 0 && Distance(npc->WorldPosition(), origin) < 6 &&
                level.ClearLine(npc->WorldPosition(), origin))
            {
                npc->knowledge |= Knowledge::Ledger | Knowledge::Published;
            }
        }
        if (!speaker)
        {
            trust[1] = Bounded(trust[1] + 12, -100, 100);
            trust[0] = Bounded(trust[0] - 10, -100, 100);
        }
        Event(
            (speaker ? speaker->name : L"\ub2f9\uc2e0") +
            std::wstring(
                L"\uc774 \uc7a5\ubd80 \ub0b4\uc6a9\uc744 \uc54c\ub838\ub2e4. \ucc45\uc784\uc744 \ubb3b\ub294 \ubaa9\uc18c\ub9ac\uc640 \uc774\ub984\uc774 \ub4dc\ub7ec\ub0a0\uae4c \ub450\ub824\uc6b4 \ubaa9\uc18c\ub9ac\uac00 \ub4a4\uc11e\uc778\ub2e4."));
        if (ledgerWet && !copied)
        {
            Event(
                L"\uc816\uc740 \uc7a5\ubd80\uc5d0 \ube48\uce78\uc774 \ub9ce\ub2e4. \uacf5\uac1c\ub41c \uc774\ub984\ub9cc\uc73c\ub85c \uadf8\ub0a0\uc758 \uc9c4\uc2e4\uc744 \ub2e8\uc815\ud560 \uc218 \uc5c6\ub2e4.");
        }
    }

    void World::OpenGate(Npc* actor)
    {
        gateOpen = true;
        flood = 0;
        // Opening the sluice endangers only records still physically in the drainage.
        if (!Holder(ledger) && Distance(level.Scene().Get(ledger).WorldPosition(), Site(0)) < 2)
        {
            ledgerWet = true;
            Event(
                L"\uc218\ubb38\uc774 \uc5f4\ub838\ub2e4. \uace8\ubaa9\uc758 \ubb3c\uc740 \ube60\uc84c\uc9c0\ub9cc, \ubc30\uc218\ub85c\uc5d0 \ub0a8\uc740 \uc7a5\ubd80\ub294 \uc816\uc5b4 \uae00\uc790\uac00 \ubc88\uc84c\ub2e4.");
        }
        else
        {
            Event(
                L"\uc218\ubb38\uc774 \uc5f4\ub838\ub2e4. \uace8\ubaa9\uc758 \ubb3c\uc740 \ube60\uc9c0\uace0, \ubd09\uc778\ub3fc \uc788\ub358 \uad6c\uc5ed\uc774 \ubaa8\uc2b5\uc744 \ub4dc\ub7ec\ub0c8\ub2e4.");
        }
        if (!actor)
        {
            Witness(level.Player().Id(), Site(1), 4, 2);
        }
        level.Scene().Get(sites[1]).model = "sluice_open";
        level.DrainFloodedLane();
        if (Npc* apprentice = Person(4))
        {
            apprentice->knowledge |= Knowledge::Plans;
            if (recordChoice == RecordChoice::Undecided)
            {
                apprentice->line =
                    L"\ubb3c\uae38\uc774 \uc5f4\ub838\ub124! \uc774\uc81c \uc9d0\uafbc\ub4e4\uc774 \ubb3c\uc5d0 \uc816\uc744 \uac71\uc815 \uc5c6\uc774 \uc774 \uace8\ubaa9\uc73c\ub85c \ub2e4\ub2d0 \uc218 \uc788\uaca0\ub2e4.";
            }
        }
        ReactToPlayer(
            L"\uc218\ubb38 \uac1c\ubc29 \u2192 \uc7a0\uaca8 \uc788\ub358 \uace8\ubaa9\uc73c\ub85c \ub2e4\uc2dc \uc9c0\ub098\ub2e4\ub2d0 \uc218 \uc788\ub2e4.");
        UpdateQuest();
    }

    void World::PlaceDrainSupport()
    {
        Actor& support = level.Scene().Create(worldRoot, "PlayerRequestedDrainRepair", ActorKind::Prop);
        support.SetWorldPosition({Site(0).x - .6f, Site(0).y, 0});
        support.model = "prop3";
        support.drawable = true;
        support.shadowWidth = 40;
    }

    void World::Step(Npc& npc, float dt, const std::vector<Npc*>& npcs)
    {
        npc.cooldown = (std::max)(0.0f, npc.cooldown - dt);
        npc.threatTime = (std::max)(0.0f, npc.threatTime - dt);
        npc.raidCooldown = (std::max)(0.0f, npc.raidCooldown - dt);
        npc.raidWindow = (std::max)(0.0f, npc.raidWindow - dt);

        if (npc.attackTime >= 0)
        {
            Perf::Scope attack(Perf::Cpu::NpcAttack);
            AdvanceNpcAttack(npc, dt);
            return;
        }
        if (IsCombatAction(npc.action))
        {
            Perf::Scope attack(Perf::Cpu::NpcAttack);
            Actor* target = level.Scene().Find(npc.target);
            if (!target || !CanEngage(npc, npc.action, *target))
            {
                Retreat(npc);
            }
            else if (BeginNpcAttack(npc, *target))
            {
                return;
            }
        }

        Position before = npc.WorldPosition();
        float budget = dt * (npc.action == Action::Raid ? 2.0f : npc.courier ? 3.6f : 1.65f);
        for (int step = 0; step < 8 && npc.waypoint < npc.path.size() && budget > 0; ++step)
        {
            Position current = npc.WorldPosition();
            Position target = npc.path[npc.waypoint];
            float d = Distance(current, target);
            if (d < .12f)
            {
                ++npc.waypoint;
            }
            else
            {
                float amount = (std::min)(d, budget);
                level.MoveActor(
                    npc, (target.x - current.x) / d * amount, (target.y - current.y) / d * amount);
                budget -= amount;
                if (Distance(npc.WorldPosition(), target) < .12f)
                {
                    ++npc.waypoint;
                }
                else
                {
                    break;
                }
            }
        }
        const Position after = npc.WorldPosition();
        float travelled = Distance(before, after);
        npc.moving = travelled > .0001f;
        if (npc.moving)
        {
            npc.visualDirection =
                CharacterPresentation::ScreenDirection(((after.x - before.x) - (after.y - before.y)) * 48,
                                                       ((after.x - before.x) + (after.y - before.y)) * 24);
            npc.phase += travelled * 5.5f;
            float screenDirection = (after.x - before.x) - (after.y - before.y);
            if (std::abs(screenDirection) > .0001f)
            {
                npc.mirrorModel = screenDirection < 0;
            }
        }
        const std::string prefix = "citizen" + std::to_string(npc.appearance) + "_";
        if (npc.moving)
        {
            CharacterPresentation::SetPose(
                npc,
                prefix,
                CharacterPresentation::SamplePose(npc.phase * CharacterPresentation::WalkFrames / 6.2831853f,
                                                  CharacterPresentation::WalkFrames,
                                                  true));
        }
        else
        {
            CharacterPresentation::SetIdle(npc, prefix + "idle");
        }
        if (npc.courier && Distance(after, WorldLayout::VillageMarket(npc.travelVillage)) < 1.2f)
        {
            npc.courierWait = (std::max)(0.0f, npc.courierWait - dt);
        }
        const bool arrived = Distance(after, npc.destination) < .8f;
        if (!arrived || npc.health <= 0)
        {
            return;
        }
        npc.actionTime += dt;
        if (npc.action == Action::Trade && npc.cooldown <= 0)
        {
            auto* merchant = dynamic_cast<Npc*>(level.Scene().Find(npc.target));
            if (merchant && Distance(npc.WorldPosition(), merchant->WorldPosition()) < 1.5f)
            {
                Exchange(npc, *merchant);
            }
            npc.cooldown = 3;
            npc.thinkTime = 0;
        }
        if (npc.action == Action::Rest && npc.actionTime > 2 && npc.food > 0 && npc.health < npc.maxHealth)
        {
            --npc.food;
            npc.health = (std::min)(npc.maxHealth, npc.health + 30);
            npc.actionTime = 0;
        }
        if (npc.action == Action::Study && npc.actionTime > 4)
        {
            ++npc.enlightenment;
            npc.actionTime = 0;
            if (npc.job == Job::Apprentice)
            {
                npc.knowledge |= Knowledge::Plans;
            }
        }
        // Exchanging hides for provisions replenishes stock without creating currency.
        if (IsMerchant(npc) && npc.hides >= 2 && npc.food < 8 && npc.cooldown <= 0 &&
            Distance(npc.WorldPosition(), npc.home) < 1.0f)
        {
            npc.hides -= 2;
            ++npc.food;
            npc.cooldown = 4;
        }
        if (npc.job != Job::Raider && npc.health < npc.maxHealth / 2 && npc.food == 0 && npc.coins >= 8)
        {
            Perf::Scope tradeScope(Perf::Cpu::NpcTrade);
            Perf::Count(Perf::Counter::NpcListReuses);
            for (Npc* merchant : npcs)
            {
                if (merchant != &npc && IsMerchant(*merchant) && merchant->IsActive() &&
                    merchant->health > 0 && merchant->food > 0 &&
                    WorldLayout::ShareMarket(npc.WorldPosition(), merchant->WorldPosition()) &&
                    Distance(merchant->WorldPosition(), npc.WorldPosition()) < 1.5f)
                {
                    npc.coins -= 8;
                    merchant->coins += 8;
                    --merchant->food;
                    ++npc.food;
                    Perf::Count(Perf::Counter::NpcTrades);
                    npc.thinkTime = 0;
                    break;
                }
            }
        }
        if (npc.action != Action::Investigate)
        {
            return;
        }
        // NPCs can implement an explicit request, but cannot take the player's evidence or choose for them.
        if (npc.variant == 0 && briefed && !repaired && Distance(npc.WorldPosition(), Site(0)) < 1.2f)
        {
            repaired = true;
            PlaceDrainSupport();
            Event(
                L"\ubbf8\ub77c\uac00 \ub2f9\uc2e0\uc758 \ubd80\ud0c1\uc73c\ub85c \ubc30\uc218\ub85c\uc5d0 \uc9c0\uc9c0\ub300\ub97c \uc138\uc6e0\ub2e4. \uce68\uc218 \uc18d\ub3c4\uac00 \uc904\uc5c8\ub2e4.");
        }
        if (npc.variant == 2 && recordChoice == RecordChoice::Authority && !controlled &&
            Distance(npc.WorldPosition(), Site(0)) < 1.2f)
        {
            controlled = true;
            Actor& cordon = level.Scene().Get(barrier);
            cordon.SetVisible(true);
            cordon.SetBlocksMovement(true);
            if (!level.AllWalkableConnected())
            {
                cordon.SetBlocksMovement(false);
            }
            Event(
                L"\uc138\ub77c\ud2b8\uac00 \ub118\uaca8\ubc1b\uc740 \uc7a5\ubd80\ub97c \ub4e4\uace0 \ubc30\uc218\ub85c \uc785\uad6c\ub97c \uc9c0\ud0a8\ub2e4. \uc7a5\ud130\ub85c \uac00\ub294 \uc606\uae38\uc740 \uc5f4\ub824 \uc788\ub2e4.");
        }
        if (npc.variant == 3 && recordChoice == RecordChoice::Sold && !dealSettled &&
            Distance(npc.WorldPosition(), Site(3)) < 1.2f)
        {
            dealSettled = true;
            Event(
                L"\uc774\uc548\uc774 \ubd80\ub450\uc5d0 \ub3c4\ucc29\ud588\ub2e4. \uc7a5\ubd80\ub294 \uc0ac\uc801\uc778 \uac70\ub798\uc5d0 \ubb36\uc600\uace0, \uac00\uc871\ub4e4\uc5d0\uac8c \uc774\ub984\uc740 \uc54c\ub824\uc9c0\uc9c0 \uc54a\uc558\ub2e4.");
        }
        if (Holder(key) == npc.Id() && !gateOpen && Distance(npc.WorldPosition(), Site(1)) < 1.2f)
        {
            OpenGate(&npc);
        }
    }

    void World::SpreadRumors(const std::vector<Npc*>& npcs)
    {
        Perf::Scope scope(Perf::Cpu::RumorUpdate);
        if (trailNotice != TrailNotice::None)
        {
            const Position board = Site(TrailStops[TrailClueCount].site);
            const Knowledge news =
                trailNotice == TrailNotice::Names ? Knowledge::TrailNames : Knowledge::TrailRoute;
            for (Npc* npc : npcs)
            {
                if (npc->health > 0 && !(npc->knowledge & news) &&
                    Distance(npc->WorldPosition(), board) < 6 && level.ClearLine(npc->WorldPosition(), board))
                {
                    npc->knowledge |= news;
                }
            }
        }

        using Cell = std::pair<int, int>;
        std::map<Cell, std::vector<size_t>> neighbours;
        std::vector<int> known;
        known.reserve(npcs.size());
        for (size_t i = 0; i < npcs.size(); ++i)
        {
            const Npc& npc = *npcs[i];
            known.push_back(npc.knowledge);
            if (npc.health > 0)
            {
                Position p = npc.WorldPosition();
                neighbours[{int(std::floor(p.x / 4)), int(std::floor(p.y / 4))}].push_back(i);
            }
        }
        for (size_t i = 0; i < npcs.size(); ++i)
        {
            const Npc& source = *npcs[i];
            if (source.health <= 0 || !known[i])
            {
                continue;
            }
            Position p = source.WorldPosition();
            int cx = int(std::floor(p.x / 4)), cy = int(std::floor(p.y / 4));
            for (int y = -1; y <= 1; ++y)
            {
                for (int x = -1; x <= 1; ++x)
                {
                    auto bucket = neighbours.find({cx + x, cy + y});
                    if (bucket == neighbours.end())
                    {
                        continue;
                    }
                    for (size_t target : bucket->second)
                    {
                        Npc& receiver = *npcs[target];
                        Perf::Count(Perf::Counter::RumorCandidates);
                        int learned = known[i] & ~receiver.knowledge;
                        if (target == i || !learned || Distance(p, receiver.WorldPosition()) > 1.6f ||
                            !level.ClearLine(p, receiver.WorldPosition()))
                        {
                            continue;
                        }
                        receiver.knowledge |= learned;
                        if (learned & Knowledge::Ledger)
                        {
                            receiver.lastLedger = source.lastLedger;
                            receiver.knownLedgerHolder = source.knownLedgerHolder;
                        }
                        receiver.lastRumorSender = source.Id();
                        receiver.lastRumorMinute = minutes;
                        ++receiver.rumorsReceived;
                        int village = SettlementAt(receiver.WorldPosition());
                        if (village >= 0)
                        {
                            ++villageStatistics[size_t(village)].rumorDeliveries;
                        }
                        Perf::Count(Perf::Counter::RumorTransfers);
                    }
                }
            }
        }
    }

    int World::VillageMood(int village, const std::vector<const Npc*>& npcs) const
    {
        int present = 0, conflict = 0, wounded = 0, trading = 0, news = 0;
        for (const Npc* npc : npcs)
        {
            if (npc->health <= 0 || SettlementAt(npc->WorldPosition()) != village)
            {
                continue;
            }
            ++present;
            conflict += npc->action == Action::Raid || npc->action == Action::Defend ? 1 : 0;
            wounded += npc->health < npc->maxHealth / 2 ? 1 : 0;
            trading += npc->action == Action::Trade ? 1 : 0;
            news += (npc->knowledge & (Knowledge::Published | Knowledge::TrailNames)) ? 1 : 0;
        }
        return conflict                      ? 0
               : wounded                     ? 1
               : village == 0 && flood >= 25 ? 2
               : village == 0 && controlled  ? 3
               : news >= 3                   ? 4
               : trading >= 3                ? 5
               : present                     ? 6
                                             : 7;
    }

    void World::UpdateVillageStatistics(float dt, const std::vector<Npc*>& npcs)
    {
        statisticsTime += dt;
        if (statisticsTime < 1)
        {
            return;
        }
        Perf::Scope scope(Perf::Cpu::VillageStatistics);
        const std::vector<const Npc*> observers(npcs.begin(), npcs.end());
        for (int village = 0; village < WorldLayout::VillageCount; ++village)
        {
            auto& stats = villageStatistics[size_t(village)];
            stats.moodSeconds[size_t(VillageMood(village, observers))] += statisticsTime;
            stats.observedSeconds += statisticsTime;
            Perf::Count(Perf::Counter::VillageMoodSamples);
        }
        statisticsTime = 0;
    }

    void World::Update(float dt)
    {
        Perf::Scope scope(Perf::Cpu::NpcUpdate);
        for (const auto& impact : level.ConsumeEnemyAttackImpacts())
        {
            auto* victim = dynamic_cast<Npc*>(level.Scene().Find(impact.target));
            const bool hit = victim && Hurt(*victim, impact.damage, impact.source);
            Perf::Count(hit ? Perf::Counter::EnemyAttackHits : Perf::Counter::EnemyAttackMisses);
        }
        UpdateQuest();
        minutes += dt; // Daily life continues; story choices remain with the player.
        auto npcs = level.Scene().Actors<Npc>(ActorKind::Npc);
        auto beasts = level.Scene().Actors<Level::Enemy>(ActorKind::Enemy);
        for (Npc* npc : npcs)
        {
            if (npc->health <= 0)
            {
                continue;
            }
            Perf::Count(Perf::Counter::NpcsUpdated);
            npc->thinkTime -= dt;
            if (npc->attackTime < 0 && npc->thinkTime <= 0)
            {
                Think(*npc, npcs, beasts);
                npc->thinkTime = 1.2f + float(npc->variant % 4) * .08f;
            }
            Step(*npc, dt, npcs);
        }
        {
            Perf::Scope story(Perf::Cpu::StoryUpdate);
            flood = !briefed || gateOpen
                        ? 0
                        : (std::min)(100, int((minutes - drainReportedAt) / (repaired ? 9 : 3)));
            gossipTime -= dt;
            if (gossipTime <= 0)
            {
                gossipTime = 2;
                SpreadRumors(npcs);
            }
        }
        UpdateVillageStatistics(dt, npcs);
        logTime -= dt;
        if (logTime <= 0)
        {
            logTime = 2;
            Log();
        }
    }

    bool World::PlayerOwnsLedger() const
    {
        return Holder(ledger) == level.Player().Id();
    }

    bool World::PlayerOwnsKey() const
    {
        return Holder(key) == level.Player().Id();
    }

    Level::PlayerStrike World::PlayerAttack()
    {
        using Level::PlayerStrike;
        PlayerStrike result = PlayerStrike::NoTarget;
        for (Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            if (npc->health <= 0)
            {
                continue;
            }
            const PlayerStrike strike = level.CheckPlayerStrike(*npc);
            if (strike == PlayerStrike::Hit && !Hurt(*npc, level.stats.Attack(), level.Player().Id()))
            {
                continue;
            }
            result = (std::max)(result, strike);
        }
        return result;
    }

    Npc* World::Nearest(float radius)
    {
        Npc* result = nullptr;
        for (Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            float d = Distance(level.Player().WorldPosition(), npc->WorldPosition());
            if (d < radius && npc->IsVisible() &&
                level.ClearLine(level.Player().WorldPosition(), npc->WorldPosition()))
            {
                result = npc;
                radius = d;
            }
        }
        return result;
    }

    bool World::CanInspect(ActorId id) const
    {
        const Actor* actor = level.Scene().Find(id);
        const bool artifact = id == ledger || id == key;
        if (!actor || !actor->IsActive() || !actor->IsVisible() ||
            (artifact ? (!drainInspected || Holder(id)) : !dynamic_cast<const Landmark*>(actor)))
        {
            return false;
        }
        const Position hero = level.Player().WorldPosition(), position = actor->WorldPosition();
        return Distance(hero, position) < (artifact ? 1.5f : 1.8f) && level.ClearLine(hero, position);
    }

    ActorId World::NearbySite() const
    {
        const ActorId goal = ObjectiveTarget();
        if (CanInspect(goal))
        {
            return goal;
        }
        for (ActorId artifact : {ledger, key})
        {
            if (CanInspect(artifact))
            {
                return artifact;
            }
        }
        for (ActorId localSite : {gingilParcelSite, ledgerAftermathSite})
        {
            if (CanInspect(localSite))
            {
                return localSite;
            }
        }
        for (ActorId site : sites)
        {
            if (CanInspect(site))
            {
                return site;
            }
        }
        return InvalidActorId;
    }

    std::wstring World::InspectionLabel(ActorId target) const
    {
        if (target == ledger)
        {
            return L"[F] \uc7a5\ubd80 \ucc59\uae30\uae30";
        }
        if (target == key)
        {
            return L"[F] \uc5f4\uc1e0 \ucc59\uae30\uae30";
        }
        const auto* site = dynamic_cast<const Landmark*>(level.Scene().Find(target));
        return site ? L"[F] " + site->label : std::wstring{};
    }

    void World::EndDialogue()
    {
        dialogue = {};
    }

    void World::AdvanceDialogue()
    {
        Perf::Scope scope(Perf::Cpu::Interaction);
        if (!dialogue.Active())
        {
            return;
        }
        if (dialogue.reviewDepth > 0)
        {
            --dialogue.reviewDepth;
            return;
        }
        if (!dialogue.pages[dialogue.page].choices.empty())
        {
            return;
        }
        if (dialogue.page + 1 >= dialogue.pages.size())
        {
            EndDialogue();
            return;
        }
        dialogue.visitedPages.push_back(dialogue.page);
        ++dialogue.page;
    }

    void World::ReviewPreviousDialoguePage()
    {
        if (dialogue.Active() && dialogue.HasPreviousPage())
        {
            ++dialogue.reviewDepth;
        }
    }

    void World::CompleteFirstQuest()
    {
        if (returned || questStep != ReportSluice)
        {
            return;
        }
        returned = true;
        RefreshLedgerAftermath();
        level.AwardExperience(120);
        level.stats.coins += 20;
        ReactToPlayer(
            L"\ubb34\uc5f0\ud56d \uc758\ub8b0 \uc644\ub8cc. \ud488\uc0af 20\ub0e5\uacfc \uacbd\ud5d8\uce58 120\uc744 \ubc1b\uc558\ub2e4. \uc7a5\ubd80\uc758 \uc218\ub808\uafbc \ub3c4\uc7a5\uc744 \ub530\ub77c \uc194\ubc14\ub78c\uc73c\ub85c \uac00 \ubcf4\uc790.");
        UpdateQuest();
    }

    void World::ChooseDialogue(size_t choice)
    {
        Perf::Scope scope(Perf::Cpu::Interaction);
        if (!dialogue.Active() || dialogue.reviewDepth > 0 ||
            choice >= dialogue.pages[dialogue.page].choices.size())
        {
            return;
        }
        const DialogueChoice selected = dialogue.pages[dialogue.page].choices[choice];
        if (selected.effect == DialogueEffect::PublishLedger)
        {
            const bool canPublish = dialogue.source == sites[2] && copied && ledgerAccountsHeard.all() &&
                                    WorldLayout::MarketAt(level.Player().WorldPosition()) == 0;
            EndDialogue();
            if (canPublish)
            {
                ChooseRecord(RecordChoice::Public);
                UpdateQuest();
            }
            return;
        }

        Actor* source = level.Scene().Find(dialogue.source);
        Npc* person = dynamic_cast<Npc*>(source);
        if (!source || (person && person->health <= 0) ||
            Distance(level.Player().WorldPosition(), source->WorldPosition()) >= (person ? 1.5f : 1.8f) ||
            !level.ClearLine(level.Player().WorldPosition(), source->WorldPosition()))
        {
            EndDialogue();
            return;
        }
        if (selected.effect == DialogueEffect::AcceptHideJob && hideJob == HideJob::Offered &&
            dialogue.source == sites[2])
        {
            hideJob = HideJob::Accepted;
            Event(
                L"\uac00\uc8fd \ub124 \uc7a5\uc744 \uad6c\ud558\uae30\ub85c \ud588\ub2e4. \uae08\ube5b \ud45c\uc2dd\uc774 \uac00\ub9ac\ud0a4\ub294 \ud070\uae38 \uc0ac\ub0e5\ud130\ub85c \uac00\uc790.");
            UpdateQuest();
        }
        else if (selected.effect == DialogueEffect::DeliverHideJob && hideJob == HideJob::Accepted &&
                 dialogue.source == sites[2] && level.stats.hides >= HideOrder)
        {
            level.stats.hides -= HideOrder;
            level.stats.coins += HideOrder * HidePayPerPiece;
            hideJob = HideJob::Delivered;
            Event(
                L"\uac00\uc8fd \ub124 \uc7a5\uc744 \ub118\uae30\uace0 24\ub0e5\uc744 \ubc1b\uc558\ub2e4. \uc57d \uc0c1\uc790\ub97c \ub4e4\uc77c \uae38\uc774 \ub9c9\ud614\ub2e4\ub294\ub370, \ubbf8\ub77c\uc5d0\uac8c \uc0ac\uc815\uc744 \ub4e4\uc5b4\ubcf4\uc790.");
            UpdateQuest();
        }
        else if (selected.effect == DialogueEffect::AcceptQuest && !briefed && hideJob == HideJob::Delivered)
        {
            briefed = true;
            drainReportedAt = minutes;
            ReactToPlayer(
                L"\ubbf8\ub77c \ub300\uc2e0 \ubc30\uc218\ub85c\ub97c \uc0b4\ud3b4\ubcf4\uae30\ub85c \ud588\ub2e4. \uae08\ube5b \ud45c\uc2dd\uc774 \uc788\ub294 \uacf3\uc5d0\uc11c F\ub85c \ub3cc \uc544\ub798\ub97c \ud655\uc778\ud558\uc790.");
            UpdateQuest();
        }
        else if (selected.effect == DialogueEffect::CompleteQuest)
        {
            CompleteFirstQuest();
        }
        else if (selected.effect == DialogueEffect::RecordLedgerAccount && questStep == HearLedgerAccounts &&
                 (person || dialogue.source == sites[2]))
        {
            const size_t index = UnheardLedgerAccount(person);
            if (index < std::size(LedgerAccounts))
            {
                ledgerAccountsHeard.set(index);
                Event(LedgerAccounts[index].journal);
                UpdateQuest();
            }
        }
        else if (selected.effect == DialogueEffect::ShareKnowledge && person)
        {
            Npc& npc = *person;
            if (Holder(ledger) == level.Player().Id() || copied)
            {
                npc.knowledge |= Knowledge::Ledger;
                npc.lastLedger = level.Player().WorldPosition();
                npc.knownLedgerHolder =
                    Holder(ledger) == level.Player().Id() ? level.Player().Id() : InvalidActorId;
            }
            if (Holder(key) == level.Player().Id())
            {
                npc.knowledge |= Knowledge::Key;
            }
            Event(
                npc.name +
                    L"\uc5d0\uac8c \ub0b4\uac00 \ucc3e\uc740 \ubb3c\uac74 \uc774\uc57c\uae30\ub97c \uc804\ud588\ub2e4.",
                false);
        }
        else if (selected.effect == DialogueEffect::RecordTrailClue ||
                 selected.effect == DialogueEffect::PostTrailNames ||
                 selected.effect == DialogueEffect::PostTrailRoute)
        {
            ApplyTrailChoice(dialogue.source, selected.effect);
        }
        else if (selected.effect == DialogueEffect::ContinueTrailAftermath)
        {
            ApplyTrailAftermathChoice(dialogue.source);
            return;
        }
        else if (selected.effect == DialogueEffect::BringParcelToMarket ||
                 selected.effect == DialogueEffect::BringParcelToHillside)
        {
            ChooseGingilDelivery(dialogue.source,
                                 selected.effect == DialogueEffect::BringParcelToMarket
                                     ? GingilParcel::ToMarket
                                     : GingilParcel::ToHillside);
        }
        if (selected.next < 0 || size_t(selected.next) >= dialogue.pages.size())
        {
            EndDialogue();
        }
        else
        {
            dialogue.visitedPages.push_back(dialogue.page);
            dialogue.page = size_t(selected.next);
        }
    }

    void World::BeginHideJob()
    {
        EndDialogue();
        dialogue.source = sites[2];
        const std::wstring speaker = L"\uc7a5\ud130 \uac8c\uc2dc\ud310";
        if (hideJob == HideJob::Offered)
        {
            dialogue.pages.push_back(
                {speaker,
                 L"\uac00\uc8fd \ub124 \uc7a5\uc744 \uad6c\ud569\ub2c8\ub2e4. \ubc24\uc0c8 \ube44\uc5d0 \uc816\uc740 \ub048\uc774 \ub04a\uc5b4\uc838 \uc57d \uc0c1\uc790\ub97c \uc218\ub808\uc5d0 \uc2e4\uc744 \uc218\uac00 \uc5c6\uc2b5\ub2c8\ub2e4. \uac00\uc8fd\uc744 \uac00\uc838\uc624\uc2dc\uba74 \ud488\uc0af 24\ub0e5\uc744 \ub4dc\ub9bd\ub2c8\ub2e4.",
                 {}});
            dialogue.pages.push_back(
                {L"\uac8c\uc2dc\ud310\uc5d0 \ub367\ubd99\uc778 \ucabd\uc9c0",
                 L"\ud070\uae38\ub85c \ub098\uac00\uba74 \uc0ac\uc2b4\uc774 \ubcf4\uc77c \uac70\uc694. \ubab0\ub824\ub4e4\uba74 \ud55c \uac78\uc74c \ubb3c\ub7ec\uc130\ub2e4\uac00 \ubca0\uc2dc\uc624. \uc4f0\ub7ec\ub728\ub9b0 \ub4a4\uc5d0\ub294 \ub5a8\uc5b4\uc9c4 \uac00\uc8fd\uc744 \ucc59\uaca8 \uc640\uc57c \ud488\uc0af\uc744 \ubc1b\uc744 \uc218 \uc788\uc18c.",
                 {{L"\uac00\uc8fd \ub124 \uc7a5\uc744 \uad6c\ud574 \uc628\ub2e4",
                   -1,
                   DialogueEffect::AcceptHideJob},
                  {L"\ub2e4\uc74c\uc5d0 \ub2e4\uc2dc \ubcf8\ub2e4", -1, DialogueEffect::None}}});
        }
        else if (level.stats.hides >= HideOrder)
        {
            dialogue.pages.push_back(
                {L"\uc7a5\ud130 \uc9d0\uafbc",
                 L"\uac00\uc8fd \uac00\uc838\uc654\ub124. \ub355\ubd84\uc5d0 \uc9d0\uc740 \ubb36\uaca0\uc5b4. \uadf8\ub7f0\ub370 \uace8\ubaa9 \ubc14\ub2e5\uc774 \uc544\uc9c1 \ubb3c\uc5d0 \uc7a0\uaca8 \uc57d \uc0c1\uc790\ub97c \ub4e4\uc77c \uc218\uac00 \uc5c6\uc5b4. \ubbf8\ub77c\uac00 \uc0b4\ud3b4\ubcf4\ub7ec \uac14\uc73c\ub2c8, \ud488\uc0af \ubc1b\uace0 \uadf8\ucabd\uc5d0\ub3c4 \ud55c\ubc88 \ub4e4\ub7ec \ubd10.",
                 {{L"\uac00\uc8fd \ub124 \uc7a5\uc744 \uac74\ub124\uace0 24\ub0e5\uc744 \ubc1b\ub294\ub2e4",
                   -1,
                   DialogueEffect::DeliverHideJob},
                  {L"\ub098\uc911\uc5d0 \uac74\ub128\ub2e4", -1, DialogueEffect::None}}});
        }
        else
        {
            dialogue.pages.push_back(
                {speaker,
                 L"\uac00\uc8fd \ub124 \uc7a5\uc774 \ud544\uc694\ud558\ub2e4. \uc0ac\uc2b4\uc744 \uc7a1\uc740 \ub4a4 E\ub85c \uc8fc\uc6cc \uc624\uc790.",
                 {}});
        }
    }

    void World::BeginLedgerAccount(size_t index, const Npc* npc)
    {
        const auto& account = LedgerAccounts[index];
        const DialogueChoice record{L"\ub4e4\uc740 \ub0b4\uc6a9\uc744 \uc77c\uc9c0\uc5d0 \ub0a8\uae34\ub2e4",
                                    -1,
                                    DialogueEffect::RecordLedgerAccount};
        const DialogueChoice later{
            L"\ub098\uc911\uc5d0 \ub2e4\uc2dc \ud655\uc778\ud55c\ub2e4", -1, DialogueEffect::None};
        if (!npc)
        {
            dialogue.pages.push_back(
                {std::wstring(account.name) + L"\uc758 \uba54\ubaa8",
                 account.note,
                 {{L"\uba54\ubaa8 \ub0b4\uc6a9\uc744 \uc77c\uc9c0\uc5d0 \ub0a8\uae34\ub2e4",
                   -1,
                   DialogueEffect::RecordLedgerAccount},
                  later}});
            return;
        }

        dialogue.pages.push_back({npc->name, account.opening, {}});
        dialogue.pages.push_back(
            {npc->name, account.context, {{account.question, 2, DialogueEffect::None}, later}});
        dialogue.pages.push_back({npc->name, account.answer, {record, later}});
    }

    void World::BeginDialogue(Npc* npc)
    {
        Perf::Scope scope(Perf::Cpu::Interaction);
        EndDialogue();
        dialogue.source = npc ? npc->Id() : sites[2];
        std::wstring name = npc ? npc->name : L"\uc7a5\ud130 \uac8c\uc2dc\ud310";
        const auto add = [&](const std::wstring& speaker, const std::wstring& text)
        {
            dialogue.pages.push_back({speaker, text, {}});
        };
        if (returned && npc && npc->variant == 4 && CanHearFrom(npc))
        {
            add(name, LedgerAftermathFor(recordChoice).haramLine);
            return;
        }
        if (trailAftermathStep == TrailAftermathStepCount && CanHearFrom(npc))
        {
            if (trailNotice == TrailNotice::Route && npc->Id() == aftermathResidents[1])
            {
                add(name,
                    L"\ucabd\uc9c0 \ubc1b\uc558\uc5b4\uc694. \uc544\ubc84\uc9c0\uac00 \ubc30\ub97c \ud0d4\ub2e4\uba74 \uc740\uc194 \ub098\ub8e8\uc5d0 \uc544\ub294 \uc0ac\ub78c\uc774 \uc788\uc744 \uac70\uc608\uc694. \uac70\uae30\ubd80\ud130 \uac00 \ubcf4\ub824\uace0\uc694.");
                return;
            }
            if (trailNotice == TrailNotice::Names && npc->Id() == aftermathResidents[0])
            {
                add(name,
                    L"\uac8c\uc2dc\ud310\uc5d0 \ub367\ubd99\uc778 \ub9d0 \ubd24\uc5b4. \uc544\uc9c1 \uc9d0\uc740 \ubabb \ub098\ub974\uc9c0\ub9cc \ub530\uc9c0\ub7ec \uc624\ub294 \uc0ac\ub78c\uc740 \uc880 \uc904\uc5c8\uc5b4.");
                return;
            }
        }
        const auto option = [&](size_t page, const std::wstring& text, int next, DialogueEffect effect)
        {
            dialogue.pages[page].choices.push_back({text, next, effect});
        };
        if (questStep == HearLedgerAccounts)
        {
            const size_t index = UnheardLedgerAccount(npc);
            if (index < std::size(LedgerAccounts))
            {
                BeginLedgerAccount(index, npc);
                return;
            }
        }
        if (npc && npc->affinity < -20)
        {
            add(name,
                L"\uac70\uae30\uc11c \uba48\ucdb0. \ub2f9\uc2e0\uc774 \ud55c \uc9d3\uc744 \uc78a\uc740 \uc904 \uc54c\uc544? \uc9c0\uae08\uc740 \ub9d0 \uc11e\uace0 \uc2f6\uc9c0 \uc54a\uc544.");
            option(0, L"\uc54c\uaca0\uc5b4. \ubb3c\ub7ec\ub0a0\uac8c.", -1, DialogueEffect::None);
            return;
        }
        if ((!npc || npc->variant == 0) && questStep == MeetMira)
        {
            add(name,
                npc ? L"\uc9d0\uafbc\ud55c\ud14c \uac00\uc8fd\uc744 \uac00\uc838\ub2e4\uc900 \uac8c \ub108\uad6c\ub098. \uace0\ub9c8\uc6cc. \ub355\ubd84\uc5d0 \uc57d \uc0c1\uc790\ub294 \ubb36\uc5c8\ub294\ub370, \uace8\ubaa9\uc5d0 \ubb3c\uc774 \ubc1c\ubaa9\uae4c\uc9c0 \ucc28\uc11c \uc548\ucabd \uc9d1\uc73c\ub85c \ub4e4\uc77c \uc218\uac00 \uc5c6\uc5b4."
                    : L"\uc9d0\uc744 \ubb36\uc744 \uac00\uc8fd\uc740 \ub9c8\ub828\ud588\ub2e4. \ubb3c\uc5d0 \uc7a0\uae34 \uace8\ubaa9\uc758 \ubc30\uc218\ub85c\ub97c \uc0b4\ud544 \uc0ac\ub78c\uc744 \uad6c\ud55c\ub2e4. \ubbf8\ub77c\uac00 \ub9c9\ud78c \uacf3\uc744 \ud45c\uc2dc\ud574 \ub450\uc5c8\ub2e4.");
            add(name,
                npc ? L"\ubc24\uc0c8 \ub0b4\ub9b0 \ube44\uc5d0 \ubc30\uc218\ub85c \ubcbd\uc774 \ubb34\ub108\uc84c\uc5b4. \ub3cc \uc0ac\uc774\ub85c \ubb54\uac00 \ubcf4\uc5ec. \uc548\ucabd\uc744 \uc0b4\ud3b4 \uc904\ub798? \ub09c \ubcbd\uc774 \ub354 \ubb34\ub108\uc9c0\uc9c0 \uc54a\uac8c \ubc1b\uccd0 \ub458\uac8c. \ubb3c\uae38\uae4c\uc9c0 \uc5f4\uba74 \ud488\uc0af 20\ub0e5\uc744 \uc904\uac8c."
                    : L"\ubb34\ub108\uc9c4 \ubc30\uc218\ub85c\uc758 \ub3cc \ud2c8\uc744 \uc0b4\ud544 \uac83. \ubb3c\uae38\uc744 \uc5f4\uace0 \ubcf4\uace0\ud558\uba74 \uc870\ud569\uc5d0\uc11c \ud488\uc0af 20\ub0e5\uc744 \uc9c0\uae09\ud55c\ub2e4.");
            option(1,
                   L"\ubc30\uc218\ub85c\ub97c \uc0b4\ud3b4\ubcf4\uace0 \uc62c\uac8c.",
                   -1,
                   DialogueEffect::AcceptQuest);
            option(1,
                   L"\uba3c\uc800 \ub2e4\ub978 \uc77c\uc744 \ubcf4\uace0 \uc62c\uac8c.",
                   -1,
                   DialogueEffect::None);
            return;
        }
        if (npc && npc->homeVillage == 0 && !drainInspected)
        {
            add(name,
                npc->job == Job::Engineer || npc->job == Job::Apprentice
                    ? L"\ube44\ub294 \uadf8\ucce4\ub294\ub370 \ub0ae\uc740 \uace8\ubaa9 \ubb3c\uc774 \uc544\uc9c1 \uc548 \ube60\uc84c\uc5b4. \uc816\uc740 \ub3cc\uc740 \ubc1f\uc9c0 \ub9d0\uace0 \ub3cc\uc544\uac00."
                : IsMerchant(*npc)
                    ? L"\uc694 \uba70\uce60 \uc57d\uac12\uc774 \uacc4\uc18d \uc624\ub974\ub124. \ud544\uc694\ud55c \uac8c \uc788\uc73c\uba74 T\ub85c \ubb3c\uac74\uc744 \ubd10."
                    : L"\ube44\uac00 \uadf8\uccd0\uc11c\uc57c \uc7a5\uc774 \uc130\uc5b4. \uc816\uc740 \uc9d0\uc744 \ub2e4\uc2dc \ub098\ub974\ub290\ub77c \ub2e4\ub4e4 \uc815\uc2e0\uc774 \uc5c6\uc9c0.");
            return;
        }
        if ((!npc || npc->variant == 0) && questStep == ReportSluice)
        {
            add(name,
                npc ? L"\ubb3c \ube60\uc9c0\ub294 \uc18c\ub9ac \ub4e4\ub9ac\uc9c0? \uc544\uae4c\uae4c\uc9c0\ub9cc \ud574\ub3c4 \ubabb \uc9c0\ub098\uac00\ub358 \uace8\ubaa9\uc73c\ub85c \uc0ac\ub78c\ub4e4\uc774 \uc9d0\uc744 \uc62e\uae30\uace0 \uc788\uc5b4. \ub124\uac00 \uc5f4\uc5b4 \uc900 \uae38\uc774\uc57c."
                    : L"\ubc30\uc218\ub85c \ubcf5\uad6c \ud655\uc778. \uad6c\uc2dc\uac00\uc9c0 \uace8\ubaa9\uc758 \ud1b5\ud589\uc774 \ub2e4\uc2dc \uc5f4\ub838\ub2e4. \uc791\uc5c5\uc744 \ub9c8\uce5c \uc0ac\ub78c\uc740 \uc644\ub8cc \ubcf4\uace0 \ud6c4 \ud488\uc0af\uc744 \ubc1b\uc544 \uac08 \uac83.");
            add(L"\ub098",
                L"\uc5f4\uc1e0\ub85c \uc218\ubb38\uc744 \uc5f4\uc5c8\uc5b4. \uc7a5\ubd80\ub294\u2026 " +
                    Consequence());
            add(name,
                npc ? L"\ub124\uac00 \uc5f4\uc5b4 \uc900 \uae38\ub85c \uc0ac\ub78c\ub4e4\uc774 \uc9d1\uc5d0 \ub3cc\uc544\uac00\uace0 \uc788\uc5b4. \uc5ec\uae30 \ud488\uc0af 20\ub0e5\uc774\uc57c. \uc7a5\ubd80 \ub05d\uc758 \ub9e4\ub4ed \ub3c4\uc7a5 \ubd24\uc5b4? \uc194\ubc14\ub78c \uc218\ub808\uafbc\ub4e4\uc774 \uc4f0\ub294 \ud45c\uc2dd\uc774\uc57c. \uc194\ubc14\ub78c \uac8c\uc2dc\ud310\uc5d0 \uac00 \ubcf4\uba74 \ubb54\uac00 \uc54c \uc218 \uc788\uc744 \uac70\uc57c."
                    : L"\ud488\uc0af 20\ub0e5 \uc9c0\uae09. \uc870\ud569\uc774 \ubcf4\uad00\ud55c \uc7a5\ubd80 \uc0ac\ubcf8\uc758 \ub05d\uc5d0 \uc194\ubc14\ub78c \uc218\ub808\uafbc\uc758 \ub9e4\ub4ed \ub3c4\uc7a5\uc774 \ucc0d\ud600 \uc788\uc74c. \uc218\ub808\uc758 \ud589\ubc29\uc740 \uc194\ubc14\ub78c \uac8c\uc2dc\ud310\uc5d0\uc11c \ud655\uc778\ud560 \uac83.");
            option(
                2,
                L"\uc77c\uc744 \ub9c8\ucce4\uc5b4. \uc57d\uc18d\ud55c \ud488\uc0af\uc744 \ubc1b\uc744\uac8c. (20\ub0e5 / \uacbd\ud5d8\uce58 120)",
                -1,
                DialogueEffect::CompleteQuest);
            option(
                2,
                L"\uc544\uc9c1 \ub458\ub7ec\ubcfc \uacf3\uc774 \uc788\uc5b4. \ubcf4\uace0\ub294 \ub098\uc911\uc5d0 \ud560\uac8c.",
                -1,
                DialogueEffect::None);
            return;
        }
        add(name,
            npc ? npc->line
                : L"\uc7a5\ud130 \uac8c\uc2dc\ud310\uc758 \uae00\uc740 \ube57\ubb3c\uc5d0 \uc816\uc5b4 \uc788\ub2e4.");
        if (npc && (npc->knowledge & (Knowledge::TrailNames | Knowledge::TrailRoute)))
        {
            dialogue.pages[0].text =
                (npc->knowledge & Knowledge::TrailNames)
                    ? L"\ub4e4\uc0d8\uc5d0 \uc774\ub984\uc744 \ubd99\uc600\ub2e4\ub294 \uc598\uae30 \ub4e4\uc5c8\uc5b4. \uc774\uc81c \uac00\uc871\ub4e4\uc774 \ucc3e\uc544\uac08 \uc218 \uc788\uaca0\uc9c0. \uadf8\ub798\ub3c4 \uadf8\ub54c \uc228\uc5b4\ub4e0 \uc774\ub4e4\uc740 \ub2e4\uc2dc \uc9d0\uc744 \uc2f8\uc57c \ud560\uc9c0\ub3c4 \ubab0\ub77c."
                    : L"\ub4e4\uc0d8\uc5d0\uc11c \uc218\ub808\uac00 \uc9c0\ub098\uac04 \uae38\uc744 \uc801\uc5b4 \ubd99\uc600\ub2e4\uba70? \uadf8\ub54c \uac19\uc774 \uac04 \uc0ac\ub78c\ub4e4\uc740 \ud55c\uc228 \ub3cc\ub838\uaca0\uc9c0. \uac00\uc871\uc744 \ucc3e\ub294 \uc0ac\ub78c\uc740 \ub610 \ubc1c\ud488\uc744 \ud314\uc544\uc57c\uaca0\uc9c0\ub9cc.";
        }
        std::wstring context;
        std::wstring answer;
        if (npc && npc->variant == 0 && returned)
        {
            context =
                L"\uace8\ubaa9\uc73c\ub85c \uc9d0\uc744 \uc62e\uae30\ub294 \uc0ac\ub78c\ub4e4 \ubcf4\uc5ec? \uac01\uc790 \ub124 \uc774\uc57c\uae30\ub97c \ub2e4\ub974\uac8c \ud558\uaca0\uc9c0\ub9cc, \uc801\uc5b4\ub3c4 \uc624\ub298\uc740 \ub3cc\uc544\uac08 \uae38\uc774 \uc0dd\uacbc\uc5b4.";
            answer =
                L"\uc774\uc81c \ub124 \uc77c\ub3c4 \ubd10\uc57c\uc9c0. \ud070\uae38\uc744 \ub530\ub77c \uc194\ubc14\ub78c \uc0ac\ub0e5\uafbc \uac70\uc810\uc73c\ub85c \uac00 \ubd10. \uc232\uc5d0\uc11c \uba39\uace0\uc0ac\ub294 \uc0ac\ub78c\ub4e4\ud55c\ud14c \ubc14\uae65 \uc0ac\uc815\uc744 \ub4e4\uc744 \uc218 \uc788\uc744 \uac70\uc57c.";
        }
        else if (npc && npc->variant == 0)
        {
            context =
                L"\uc5f4\uc1e0\ub294 \uc218\ubb38\uc5d0, \uc7a5\ubd80\ub294 \uc0ac\ub78c\ub4e4\uc5d0\uac8c \ud544\uc694\ud55c \ubb3c\uac74\uc774\uc57c. \ub458\uc744 \ud55c\uaebc\ubc88\uc5d0 \ud574\uacb0\ud558\ub824\uace0 \uc11c\ub450\ub974\uc9c0 \ub9c8. \uc7a5\ubd80\ub97c \uac74\uc9c4 \ub4a4 \uac8c\uc2dc\ud310\uc5d0\uc11c \uc0ac\ubcf8\ubd80\ud130 \ub0a8\uaca8.";
            answer =
                gateOpen
                    ? L"\ubb3c\uae38\uc740 \uc5f4\ub838\uc5b4. \uc7a5\ubd80\ub97c \uc5b4\ub5bb\uac8c \ucc98\ub9ac\ud588\ub294\uc9c0\uae4c\uc9c0 \uc815\ub9ac\ub418\uba74 \ub2e4\uc2dc \uc640. \uc57d\uc18d\ud55c \ud488\uc0af\uc740 \ucc59\uaca8 \ub458\uac8c."
                    : L"\ubc30\uc218\ub85c \uc548\ucabd \ud654\ubb3c \uc0c1\uc790\ubd80\ud130 \uc0b4\ud3b4\ubd10. \uc7a5\ubd80\uc640 \uc5f4\uc1e0\ub97c \ud558\ub098\uc529 \ucc59\uae34 \ub2e4\uc74c \uc61b \uc218\ubb38\uc73c\ub85c \uac00\uba74 \ub3fc. \uc5f4\uc1e0\ub97c \ub9e1\uae38 \uc0dd\uac01\uc774\uba74 \ub098\ub098 \ud558\ub78c\uc5d0\uac8c \uba3c\uc800 \ub9d0\ud574.";
        }
        else if (npc && npc->variant == 1)
        {
            context =
                L"\ub0b4 \ub3d9\uc0dd\ub3c4 \uadf8\ub54c \uc0ac\ub77c\uc84c\uc5b4. \uad00\uccad \uae30\ub85d\uc5d0\ub294 \uc774\ub984 \uc606\uc5d0 \uc2e4\uc885\uc774\ub77c\uace0 \ud55c \uc904 \uc801\ud600 \uc788\ub354\ub77c. \uc5f4\ub450 \ud574\uac00 \uc9c0\ub0ac\ub294\ub370\ub3c4 \ub204\uac00 \ub9c8\uc9c0\ub9c9\uc73c\ub85c \ubd24\ub294\uc9c0\uc870\ucc28 \ubab0\ub77c.";
            answer =
                recordChoice == RecordChoice::Public
                    ? L"\ub124\uac00 \uc774\ub984\uc744 \uaebc\ub0b4 \uc900 \ub355\uc5d0 \uc11c\ub85c \ub9d0\uc744 \ub9de\ucdb0 \ubcfc \uc218 \uc788\uac8c \ub410\uc5b4. \uace0\ub9d9\ub2e4\ub294 \uc0ac\ub78c\ub9cc \uc788\ub294 \uac74 \uc544\ub2c8\uc57c. \uc544\uc9c1 \uc228\uace0 \uc2f6\uc740 \uac00\uc871\ub3c4 \uc788\uac70\ub4e0."
                    : L"\ucc3e\uac8c \ub418\uba74 \uc0ac\ubcf8\uc744 \ub0a8\uaca8 \uc918. \uc6d0\ubcf8\uc744 \uc5b4\ub514\uc5d0 \ub9e1\uae30\ub4e0 \uc774\ub984\uae4c\uc9c0 \uc0ac\ub77c\uc9c0\uac8c \ud558\uc9c4 \ub9d0\uc544 \uc918. \uadf8\ub807\ub2e4\uace0 \uc900\ube44\ub3c4 \uc5c6\uc774 \uc0ac\ub78c\ub4e4 \uc55e\uc5d0\uc11c \uc77d\ub294 \uac74\u2026 \uac81\uc774 \ub098.";
        }
        else if (npc && npc->variant == 2)
        {
            context =
                L"\ub204\uac00 \ub204\uad6c\ub97c \ubc84\ub838\ub2e4\ub294 \ub9d0\uc774 \uc7a5\ud130\uc5d0 \ub3cc\uace0 \uc788\uc18c. \uc544\uc9c1 \ud655\uc778\ub3c4 \uc548 \ub41c \ub9d0 \ub54c\ubb38\uc5d0 \uc774\uc6c3\ub07c\ub9ac \uc0bf\ub300\uc9c8\uc744 \ud574. \ub098\ub294 \uadf8\uac78 \ub9c9\uc73c\ub7ec \uc654\uc18c.";
            answer =
                controlled
                    ? L"\uc7a5\ubd80\ub294 \uc811\uc218\ud588\uc18c. \ud604\uc7a5\uc740 \ub2f9\ubd84\uac04 \ud1b5\uc81c\ud560 \uac70\uc694. \uac00\uc871\ub4e4\uc774 \ub2f5\ub2f5\ud574\ud558\ub294 \uac74 \uc54c\uc9c0\ub9cc, \uc870\uc0ac \uc804\uc5d0 \ud6fc\uc190\ub418\ub294 \uc99d\uac70\ubd80\ud130 \ub9c9\uc544\uc57c \ud558\uc624."
                    : L"\uad00\uccad\uc5d0 \uc6d0\ubcf8\uc744 \ub9e1\uae30\uba74 \ub300\uac00\ub85c 30\ub0e5\uc744 \uc9c0\uae09\ud558\uaca0\uc18c. \ub300\uc2e0 \ud604\uc7a5 \ucd9c\uc785\uc740 \uc81c\ud55c\ub420 \uac70\uc694. \uc548\uc815\uc774 \ud544\uc694\ud558\ub2e4\ub294 \ub0b4 \ub9d0\uacfc, \uac00\uc871\ub4e4\uc758 \uc54c \uad8c\ub9ac \uc0ac\uc774\uc5d0\uc11c \ud310\ub2e8\ud558\uc2dc\uc624. \uacb0\uc815\ud588\ub2e4\uba74 \uc7a5\ud130\uc5d0\uc11c \ub0b4 \uacc1\uc5d0 \uc640 T\ub85c \ub118\uae30\uc2dc\uc624.";
        }
        else if (npc && npc->variant == 3)
        {
            context =
                L"\uc57d\uac12\uc774 \ub610 \uc62c\ub790\ub354\ub77c. \uc9c4\uc2e4\uc744 \uc548\ub2e4\uace0 \ubc25\uc774 \uc0dd\uae30\ub294 \uac74 \uc544\ub2c8\uc796\uc544. \uadf8\ub807\ub2e4\uace0 \ubaa8\ub978 \ucc99\ud558\ub294 \uac12\uc774 \uc2fc \uac83\ub3c4 \uc544\ub2c8\uace0.";
            answer =
                recordChoice == RecordChoice::Sold
                    ? L"\uc6d0\ubcf8\uc740 \ub0b4\uac00 \uac00\uc838\uac14\uc9c0. \uc57d\uc18d\ud55c \ub3c8\ub3c4 \uc92c\uace0. \uadf8 \uc774\ub984\ub4e4\uc774 \uc5b4\ub514\ub85c \ud758\ub7ec\uac08\uc9c0\ub294\u2026 \uac70\ub798\uac00 \ub05d\ub09c \ub4a4\uae4c\uc9c0 \ubcf4\uc7a5\ud55c \uac74 \uc544\ub2c8\uc57c."
                    : L"\uc6d0\ubcf8\uc774\uba74 40\ub0e5. \uad00\uccad\ubcf4\ub2e4 \ub354 \uccd0\uc904\uac8c. \ub2e4\ub9cc \uadf8 \ub4a4\uc5d0 \ub204\uad6c \uc190\uc5d0 \ub4e4\uc5b4\uac08\uc9c0\ub294 \ubb3b\uc9c0 \ub9c8. \ud314 \uc0dd\uac01\uc774 \uc815\ud574\uc9c0\uba74 \uc7a5\ud130\uc5d0\uc11c \ub0b4 \uacc1\uc5d0 \uc640 T\ub85c \uac70\ub798\ud574.";
        }
        else if (npc && npc->variant == 4)
        {
            context =
                L"\uc6b0\ub9ac \uc9d1\ub3c4 \uc800 \ub0ae\uc740 \uace8\ubaa9\uc5d0 \uc788\uc5b4. \uc5b4\uba38\ub2c8\uac00 \ubb3c \ub4e4\uae30 \uc804\uc5d0 \uc300\ub3c5\ubd80\ud130 \uc62e\uae30\ub7ac\ub294\ub370, \uc218\ubb38\ub9cc \uc5f4\uba74 \uad1c\ucc2e\uc744 \uc904 \uc54c\uc558\uc5b4. \uc5f4\uc1e0\uac00 \uc5c6\uc5b4\uc11c \uc544\ubb34\uac83\ub3c4 \ubabb \ud588\uc9c0\ub9cc.";
            answer =
                gateOpen
                    ? L"\uc774\uc81c \uc9d1\uc5d0 \uac08 \uc218 \uc788\uc5b4. \uae38\uc774 \uc5f4\ub9b0 \uac78 \ubcf4\ub2c8\uae4c, \uc218\ubb38\uc744 \uace0\uce58\ub294 \uc77c\uc774 \uadf8\ub0e5 \uc1f3\ub369\uc774 \ub9cc\uc9c0\ub294 \uac74 \uc544\ub2c8\ub77c\ub294 \uc0dd\uac01\uc774 \ub4e4\uc5b4."
                    : L"\uc5f4\uc1e0\uac00 \uc788\uc73c\uba74 \uc9c1\uc811 \uc5f4\uc5b4\ub3c4 \ub3fc. \ubb34\uc12d\uac70\ub098 \ub2e4\ub978 \uc77c\uc744 \ubd10\uc57c \ud558\uba74 \uc7a5\ud130\uc5d0\uc11c \ub0b4 \uacc1\uc5d0 \uc640 T\ub85c \ub9e1\uaca8 \uc918. \uc7a5\ubd80\ub294 \ubb3c\uc5d0 \uc4f8\ub9ac\uae30 \uc804\uc5d0 \uba3c\uc800 \ucc59\uae30\uace0.";
        }
        else if (npc && npc->job == Job::Hunter)
        {
            context =
                L"\uc0ac\ub0e5\uc740 \ucde8\ubbf8\uac00 \uc544\ub2c8\uc57c. \uac00\uc8fd\uc744 \ud314\uc544\uc57c \uc57d\ub3c4 \uc0ac\uace0 \uc300\ub3c4 \uc0ac\uc9c0. \uc694\uc0cc \uc9d0\uc2b9\ubcf4\ub2e4 \uc232\uae38\uc5d0\uc11c \ub9cc\ub098\ub294 \uc0ac\ub78c\uc774 \ub354 \ubb34\uc11c\uc6b8 \ub54c\ub3c4 \uc788\uc5b4.";
            answer =
                L"\ub9c8\uc744 \ubc16 \uc194\ubc14\ub78c \uac70\uc810\ubd80\ud130 \ucc3e\uc544\ubd10. \ud070\uae38\uc744 \ub193\uce58\uc9c0 \ub9d0\uace0. \uac00\uc8fd\uc740 \uc7a5\ud130 \uc0c1\uc778\uc5d0\uac8c \ud314 \uc218 \uc788\uc5b4. \ub2e4\ucce4\uc73c\uba74 \uc57d\ubd80\ud130 \ucc59\uaca8. \uc8fd\uc73c\uba74 \ud488\uc0af\uc774\uace0 \ubb50\uace0 \uc5c6\uc73c\ub2c8\uae4c.";
        }
        else if (npc && (npc->job == Job::Merchant || npc->job == Job::Broker))
        {
            context =
                L"\uc5ed\ubcd1 \ub3cc\uace0 \uae38\uc774 \ub9c9\ud600\uc11c \ubb3c\uac74 \uad6c\ud558\ub294 \uac83\ub3c4 \uc77c\uc774\uc57c. \uac12\uc774 \uc62c\ub790\ub2e4\uace0 \ub098\ub9cc \ud0d3\ud558\uc9c0\ub294 \ub9c8. \ub098\ub3c4 \uc624\ub298 \ud314\uc544\uc57c \ub0b4\uc77c \uc7a5\uc744 \uc5f4\uc9c0.";
            answer =
                L"\uc7a5\ud130\uc5d0\uc11c T\ub85c \uac70\ub798\ud560 \uc218 \uc788\uc5b4. \uac00\uc8fd\uc740 6\ub0e5\uc5d0 \uc0ac\uace0, \ud68c\ubcf5\uc57d\uc740 8\ub0e5\uc774\uc57c. \uadf8\ub0e5 \uc774\uc57c\uae30\ub9cc \ud588\ub2e4\uace0 \ubb3c\uac74\uc744 \uac00\uc838\uac00\uc9c4 \uc54a\uc73c\ub2c8 \ud544\uc694\ud55c \uac78 \uc0dd\uac01\ud574 \ubd10.";
        }
        else if (npc && npc->job == Job::Raider)
        {
            context =
                L"\ub9c8\uc744 \uc0ac\ub78c\ub4e4\uc740 \uc6b0\ub9ac\uac00 \uc232\uc5d0\uc11c \ubb58 \uba39\uace0 \uc0ac\ub294\uc9c0 \uad00\uc2ec\ub3c4 \uc5c6\uc9c0. \uadf8\ub807\ub2e4\uace0 \uc6b0\ub9ac\uac00 \ud558\ub294 \uc77c\uc774 \ub5b3\ub5b3\ud558\ub2e4\ub294 \uac74 \uc544\ub2c8\uc57c.";
            answer =
                L"\uc774 \uadfc\ucc98\uc5d0\uc120 \uc8fc\uba38\ub2c8\ub97c \uc798 \uac04\uc218\ud574. \uad81\ud574\uc11c \ube7c\uc557\ub294 \uc0ac\ub78c\ub3c4, \uadf8\ub0e5 \uc26c\uc6cc\uc11c \ube7c\uc557\ub294 \uc0ac\ub78c\ub3c4 \uc788\uc73c\ub2c8\uae4c.";
        }
        else if (npc && npc->homeVillage != 0)
        {
            context =
                (npc->knowledge & Knowledge::Published)
                    ? L"\ubb34\uc5f0\ud56d\uc5d0\uc11c \uc61b \uc7a5\ubd80\ub97c \uacf5\uac1c\ud588\ub2e4\uba70? \uc5ec\uae30\uae4c\uc9c0 \uc628 \uc0ac\ub78c\uc774 \uc804\ud574 \uc92c\uc5b4. \ub204\uad6c\ub294 \uc9c4\uc2e4\uc744 \ubc18\uae30\uace0 \ub204\uad6c\ub294 \uc774\ub984\uc774 \ub4dc\ub7ec\ub0a0\uae4c \uac81\ub0b8\ub2e4\ub354\ub77c."
                    : L"\ubb34\uc5f0\ud56d\uc758 \uc790\uc138\ud55c \uc0ac\uc815\uc740 \uc544\uc9c1 \ubabb \ub4e4\uc5c8\uc5b4. \uae38\uc744 \uac74\ub108\uc628 \uc0ac\ub78c\uc774 \uc788\uc5b4\uc57c \uc18c\uc2dd\ub3c4 \ub2ff\uc9c0. \uc5ec\uae30\uc120 \uc7a5\uc0ac\ud558\uace0 \uc544\ud508 \uc2dd\uad6c \ucc59\uae30\uae30\ub3c4 \ubc14\ube60.";
            answer =
                npc->courier
                    ? L"\uc774\uc6c3 \uc7a5\ud130\uae4c\uc9c0 \uc9c1\uc811 \uac78\uc5b4\uac00. \ub4e4\uc740 \uc774\uc57c\uae30\ub3c4 \uac70\uae30\uc11c \ub9cc\ub09c \uc0ac\ub78c\ud55c\ud14c\ub9cc \uc804\ud558\uc9c0. \ub0b4\uac00 \ub3cc\uc544\uc624\uae30 \uc804\uc5d0 \uc77c\uc774 \ub2ec\ub77c\uc84c\uc744 \uc218\ub3c4 \uc788\uc5b4."
                    : L"\ud070\uae38\uc5d0 \uc9d0\uc2b9\uc774 \ub9ce\uc544\uc84c\uc5b4. \uc7a5\uc0ac\uafbc\ub4e4\uc774 \uc624\uac00\uc57c \uba39\uc744\uac70\ub9ac\ub3c4 \uc18c\uc2dd\ub3c4 \ub4e4\uc5b4\uc624\ub294\ub370, \ud63c\uc790 \ub5a0\ub098\uae30\ub294 \uac81\ub098\ub354\ub77c.";
        }
        else if (npc && npc->job == Job::Scholar)
        {
            context =
                L"\uc5ed\ubcd1\ubcf4\ub2e4 \uba3c\uc800 \ud37c\uc9c0\ub294 \uac8c \uc18c\ubb38\uc774\uc9c0. \ub204\uac00 \uc4f4 \uae30\ub85d\uc778\uc9c0, \ub204\uac00 \uc9c0\uc6e0\ub294\uc9c0\ub3c4 \ubaa8\ub974\uba74\uc11c \uc885\uc774\uc5d0 \uc801\ud614\ub2e4\ub294 \uc774\uc720\ub85c \ubbff\uac8c \ub418\ub2c8\uae4c.";
            answer =
                L"\uc7a5\ubd80\uc758 \uc774\ub984\uc774 \uc9c4\uc9dc\ub77c\uace0 \ud574\ub3c4 \uadf8 \uc774\ub984\uc744 \uc54c\ub9b4 \uad8c\ub9ac\uac00 \ub124\uac8c \uc788\ub294\uc9c0\ub294 \ub2e4\ub978 \ubb38\uc81c\uc57c. \uadf8\ub798\ub3c4 \uac10\ucd94\ub294 \uac8c \ub298 \uc870\uc2ec\uc2a4\ub7ec\uc6b4 \uc120\ud0dd\uc778 \uac74 \uc544\ub2c8\uaca0\uc9c0.";
        }
        else
        {
            context =
                L"\ube44\uac00 \uadf8\ucce4\ub2e4\uace0 \uc0b4\ub9bc\uc774 \uc800\uc808\ub85c \ub9c8\ub974\ub294 \uac74 \uc544\ub2c8\ub354\ub77c. \uc816\uc740 \uc774\ubd88 \ub110\uace0, \uc300 \ucc59\uae30\uace0\u2026 \uc544\ud508 \uc2dd\uad6c\uac00 \uc788\uc73c\uba74 \ubb3c \ud55c \ubc14\uac00\uc9c0\ub3c4 \uc544\uc26c\uc6cc.";
            answer =
                gateOpen
                    ? L"\uc0c8\ub85c \uc5f4\ub9b0 \uace8\ubaa9\uc73c\ub85c \ub3cc\uc544\uac00\ub2c8\uae4c \ud6e8\uc52c \ube68\ub77c. \ub124\uac00 \ubb58 \uacb0\uc815\ud588\ub294\uc9c0\ub294 \ub2e4 \ubab0\ub77c\ub3c4, \uc624\ub298 \uae38\uc744 \uc4f8 \uc218 \uc788\uac8c \ub41c \uac74 \uc54c\uc544."
                    : L"\ubbf8\ub77c\uac00 \uc218\ub85c\ub97c \ubd99\uc7a1\uace0 \uc788\uc5b4. \ubb3c\uae38\uc774 \uc5f4\ub9ac\uba74 \uc9d1\uc73c\ub85c \ub3cc\uc544\uac08 \uc218 \uc788\uc744 \ud150\ub370. \ub098\ub294 \uc7a5\ubd80\ubcf4\ub2e4 \uc624\ub298 \uc800\ub141\uc774 \uba3c\uc800 \uac71\uc815\uc774\uc57c.";
        }
        add(name, context);
        option(1, L"\uc870\uae08 \ub354 \ub4e4\ub824\uc918.", 2, DialogueEffect::None);
        const bool canShare =
            npc && (Holder(ledger) == level.Player().Id() || copied || Holder(key) == level.Player().Id());
        if (canShare)
        {
            option(
                1,
                L"\ub0b4\uac00 \ucc3e\uc740 \ubb3c\uac74 \uc774\uc57c\uae30\ub97c \ud574\uc904\uac8c. (\uc815\ubcf4 \uc804\ub2ec)",
                3,
                DialogueEffect::ShareKnowledge);
        }
        option(1, L"\uc774\uc57c\uae30 \uace0\ub9c8\uc6cc. \uac00 \ubcfc\uac8c.", -1, DialogueEffect::None);
        add(name, answer);
        option(2,
               L"\uc54c\uaca0\uc5b4. \uc5b4\ub5bb\uac8c \ud560\uc9c0\ub294 \ub0b4\uac00 \uc815\ud560\uac8c.",
               -1,
               DialogueEffect::None);
        add(name,
            L"\ub124\uac00 \uc9c1\uc811 \ubd24\ub2e4\ub294 \uac70\uc9c0? \uadf8\uac74 \uae30\uc5b5\ud574 \ub458\uac8c. \ub2e4\ub978 \uc0ac\ub78c\uc5d0\uac8c \uc774\uc57c\uae30\ud558\uae30 \uc804\uc5d4 \ud55c \ubc88 \ub354 \uc0dd\uac01\ud574.");
        option(3, L"\uc5ec\uae30\uae4c\uc9c0 \uc774\uc57c\uae30\ud560\uac8c.", -1, DialogueEffect::None);
    }

    void World::BeginTrailDialogue(const Landmark& board)
    {
        EndDialogue();
        dialogue.source = board.Id();
        if (trailNotice != TrailNotice::None)
        {
            const wchar_t* notice =
                trailNotice == TrailNotice::Names
                    ? L"\uc5f4\ub450 \ud574 \uc804 \uc57d \uc218\ub808\uc5d0 \ud0c4 \uc0ac\ub78c\uc744 \ucc3e\uc2b5\ub2c8\ub2e4. \uc625\ubd84, \ub3cc\uc774, \uc900\uce58. \uc194\ubc14\ub78c\uc5d0\uc11c \uae34\uae38\uacfc \uc740\uc194\uc744 \uac70\uccd0 \ub4e4\uc0d8\uc5d0 \ub2ff\uc558\uc2b5\ub2c8\ub2e4. \uc544\ub294 \uac83\uc774 \uc788\ub2e4\uba74 \ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0 \uae00\uc744 \ub0a8\uaca8 \uc8fc\uc2ed\uc2dc\uc624."
                    : L"\uc5f4\ub450 \ud574 \uc804 \uc57d \uc218\ub808\uac00 \uc194\ubc14\ub78c\uc5d0\uc11c \uae34\uae38\uacfc \uc740\uc194\uc744 \uac70\uccd0 \ub4e4\uc0d8\uc5d0 \ub2ff\uc558\uc2b5\ub2c8\ub2e4. \uadf8\ub0a0 \ubc24 \uae38\uc744 \uc9c0\ub098\uac70\ub098 \uc218\ub808\ub97c \ubcf8 \ubd84\uc740 \ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0 \uae00\uc744 \ub0a8\uaca8 \uc8fc\uc2ed\uc2dc\uc624.";
            dialogue.pages.push_back({TrailStops[TrailClueCount].speaker, notice, {}});
            if (trailNotice == TrailNotice::Names && trailAftermathStep == TrailAftermathStepCount)
            {
                dialogue.pages.push_back(
                    {TrailStops[TrailClueCount].speaker,
                     L"\ub367\ubd99\uc784. \uc704 \uc774\ub984\uc740 \uadf8\ub0a0 \uc57d \uc218\ub808\uc5d0 \ud0c4 \uc0ac\ub78c\ub4e4\uc758 \uc774\ub984\uc785\ub2c8\ub2e4. \uc57d\uc774 \uc0ac\ub77c\uc9c4 \uc77c\uc744 \ub204\uac00 \uc800\uc9c8\ub800\ub294\uc9c0\ub294 \ud655\uc778\ub41c \ubc14 \uc5c6\uc2b5\ub2c8\ub2e4. \ubcf4\uac70\ub098 \ub4e4\uc740 \uc77c\uc774 \uc788\ub2e4\uba74 \ub4e4\uc0d8 \uac8c\uc2dc\ud310\uc5d0 \ub0a8\uaca8 \uc8fc\uc2ed\uc2dc\uc624.",
                     {}});
            }
            return;
        }

        const TrailStop& stop = TrailStops[trailClues];
        dialogue.pages.push_back({stop.speaker, stop.text, {}});
        auto& choices = dialogue.pages.back().choices;
        if (trailClues < TrailClueCount)
        {
            choices.push_back({stop.choice, -1, DialogueEffect::RecordTrailClue});
        }
        else
        {
            choices.push_back(
                {L"\uac00\uc871\uc774 \uc54c\uc544\ubcfc \uc218 \uc788\uac8c \uc774\ub984\uacfc \uae38\uc744 \ubd99\uc778\ub2e4",
                 -1,
                 DialogueEffect::PostTrailNames});
            choices.push_back(
                {L"\uc2e0\uc6d0\uc774 \ub4dc\ub7ec\ub098\uc9c0 \uc54a\uac8c \uc9c0\ub098\uac04 \uae38\ub9cc \ubd99\uc778\ub2e4",
                 -1,
                 DialogueEffect::PostTrailRoute});
        }
        choices.push_back(
            {L"\uc9c0\uae08\uc740 \uac8c\uc2dc\ud310\uc744 \ub36e\ub294\ub2e4", -1, DialogueEffect::None});
    }

    const wchar_t* World::TrailResult() const
    {
        return trailNotice == TrailNotice::Names
                   ? L"\ub4e4\uc0d8\uc5d0 \uc774\ub984\uc744 \ubd99\uc600\ub2e4. \uac00\uc871\uc774 \uc54c\uc544\ubcfc \uc218 \uc788\uac8c \ub41c \ub9cc\ud07c, \uc228\uc5b4 \uc9c0\ub0b4\ub358 \uc0ac\ub78c\ub4e4\uc758 \uc774\ub984\ub3c4 \ud37c\uc9c4\ub2e4."
                   : L"\ub4e4\uc0d8\uc5d0 \uc218\ub808\uac00 \uc9c0\ub098\uac04 \uae38\ub9cc \ubd99\uc600\ub2e4. \uc228\uc5b4 \uc9c0\ub0b4\ub358 \uc774\ub4e4\uc758 \uc2e0\uc6d0\uc740 \uc9c0\ucf30\uc9c0\ub9cc, \uac00\uc871\ub4e4\uc740 \ub354 \uae30\ub2e4\ub824\uc57c \ud55c\ub2e4.";
    }

    void World::ApplyTrailChoice(ActorId board, DialogueEffect effect)
    {
        if (!returned || trailNotice != TrailNotice::None || board != sites[TrailStops[trailClues].site])
        {
            return;
        }

        const Position hero = level.Player().WorldPosition();
        const Position position = level.Scene().Get(board).WorldPosition();
        if (!level.ClearLine(hero, position))
        {
            return;
        }

        if (trailClues < TrailClueCount)
        {
            if (effect != DialogueEffect::RecordTrailClue)
            {
                return;
            }
            if (trailClues == 0)
            {
                level.AwardExperience(40);
            }
            Event(TrailStops[trailClues].result);
            ++trailClues;
        }
        else
        {
            if (effect != DialogueEffect::PostTrailNames && effect != DialogueEffect::PostTrailRoute)
            {
                return;
            }
            trailNotice = effect == DialogueEffect::PostTrailNames ? TrailNotice::Names : TrailNotice::Route;
            level.AwardExperience(100);
            consequence = TrailResult();
            Event(consequence + L" \u00b7 \uacbd\ud5d8\uce58 100");
        }
        UpdateQuest();
    }

    ActorId World::TrailAftermathTarget() const
    {
        if (trailNotice == TrailNotice::None || trailAftermathStep >= TrailAftermathStepCount)
        {
            return InvalidActorId;
        }

        const auto& beat = AftermathFor(trailNotice, trailAftermathStep);
        if (beat.resident >= 0)
        {
            const auto* person =
                dynamic_cast<const Npc*>(level.Scene().Find(aftermathResidents[beat.resident]));
            if (CanHearFrom(person) && person->IsVisible())
            {
                return person->Id();
            }
        }
        return sites[TrailStops[TrailClueCount].site];
    }

    void World::BeginTrailAftermathDialogue(ActorId source)
    {
        const auto& beat = AftermathFor(trailNotice, trailAftermathStep);
        const bool readNote = beat.resident >= 0 && source == sites[TrailStops[TrailClueCount].site];
        EndDialogue();
        dialogue.source = source;
        dialogue.pages.push_back(
            {readNote ? TrailStops[TrailClueCount].speaker : beat.speaker,
             readNote ? beat.note : beat.text,
             {{beat.choice, -1, DialogueEffect::ContinueTrailAftermath},
              {L"\ub098\uc911\uc5d0 \ub2e4\uc2dc \uc628\ub2e4", -1, DialogueEffect::None}}});
    }

    void World::ApplyTrailAftermathChoice(ActorId source)
    {
        EndDialogue();
        if (source == InvalidActorId || source != TrailAftermathTarget())
        {
            return;
        }

        const auto& beat = AftermathFor(trailNotice, trailAftermathStep);
        ++trailAftermathStep;
        ReactToPlayer(beat.result);
        UpdateQuest();

        if (trailAftermathStep == TrailAftermathStepCount)
        {
            dialogue.chapterSummary = true;
            dialogue.pages.push_back({ChapterTitle, ChapterSummary(), {}});
        }
    }

    std::wstring World::ChapterSummary() const
    {
        const wchar_t* ledgerResult =
            recordChoice == RecordChoice::Public
                ? L"\uc7a5\ubd80\ub97c \uacf5\uac1c\ud588\ub2e4. \uac00\uc871\ub4e4\uc774 \uc99d\uc5b8\ud560 \uae38\uc774 \uc5f4\ub838\uace0, \uc228\uc5b4 \uc0b4\ub358 \uc0ac\ub78c\ub4e4\uc758 \uc774\ub984\ub3c4 \ud37c\uc84c\ub2e4."
            : recordChoice == RecordChoice::Authority
                ? L"\uc7a5\ubd80\ub97c \uad00\uccad\uc5d0 \ub9e1\uacbc\ub2e4. \uae30\ub85d\uc744 \uc5b8\uc81c, \uc5b4\ub514\uae4c\uc9c0 \uc54c\ub9b4\uc9c0\ub294 \uad00\uccad\uc774 \uc815\ud558\uac8c \ub410\ub2e4."
                : L"\uc7a5\ubd80\ub97c \ud314\uc558\ub2e4. \uc6d0\ubcf8\uc740 \ubd80\ub450 \uc0c1\ud68c\uc758 \uc190\uc73c\ub85c \ub118\uc5b4\uac14\uace0, \uc7a5\ud130\uc5d4 \uacf5\uac1c\ub418\uc9c0 \uc54a\uc558\ub2e4.";
        return std::wstring(ledgerResult) + L"\n\n" +
               AftermathFor(trailNotice, TrailAftermathStepCount - 1).result;
    }

    void World::RefreshLedgerAftermath()
    {
        auto& site = static_cast<Landmark&>(level.Scene().Get(ledgerAftermathSite));
        if (!returned || recordChoice == RecordChoice::Undecided)
        {
            site.SetVisible(false);
            return;
        }

        const auto& visit = LedgerAftermathFor(recordChoice);
        site.SetWorldPosition(Reachable(WorldLayout::Town(visit.x, visit.y)));
        site.label = visit.label;
        site.SetVisible(true);
    }

    void World::RefreshGingilParcel()
    {
        auto& parcel = static_cast<Landmark&>(level.Scene().Get(gingilParcelSite));
        const auto& location = GingilLocations[size_t(gingilParcel)];
        const Position center = WorldLayout::Waystation();
        parcel.SetWorldPosition(Reachable({center.x + location.x, center.y + location.y, 0}));
        parcel.label = location.label;
        parcel.model = gingilParcel == GingilParcel::ToMarket || gingilParcel == GingilParcel::ToHillside
                           ? "notice"
                           : "loot0";
    }

    void World::BeginGingilParcelDialogue(ActorId source)
    {
        const auto* keeper = dynamic_cast<const Npc*>(level.Scene().Find(gingilKeeper));
        EndDialogue();
        dialogue.source = source;
        const bool note = source == gingilParcelSite;
        dialogue.pages.push_back(
            {note ? L"\uafb8\ub7ec\ubbf8\uc5d0 \ubb36\uc778 \ucabd\uc9c0" : GingilKeeperName,
             note
                 ? L"\ubcf5\ub840\uac00 \ub0a8\uae34 \uae00\uc774\ub2e4. \uc624\ub298 \uae34\uae38\uc5d0 \ub4e4\uc5b4\uc628 \uc57d\uc740 \uc774 \uafb8\ub7ec\ubbf8\ubfd0\uc774\ub2e4. \uc7a5\ud130\uc5d0 \uc904 \uc120 \uc0ac\ub78c\ub3c4 \ub9ce\uace0, \ube44\ud0c8\uc9d1\uc5d0\uc120 \uc553\ub294 \uc2dd\uad6c\ub97c \ub450\uace0 \ub098\uc62c \uc0ac\ub78c\uc774 \uc5c6\ub2e4."
             : CanHearFrom(keeper) && (keeper->knowledge & Knowledge::Published)
                 ? L"\ubb34\uc5f0\ud56d\uc5d0\uc11c \uc7a5\ubd80\ub97c \uacf5\uac1c\ud588\ub2e4\uc8e0? \uc5ec\uae30\uc11c\ub3c4 \uc57d\uc744 \ub204\uac00 \uac00\uc838\uac14\ub0d0\uba70 \uc904 \uc120 \uc0ac\ub78c\ub4e4\uc774 \uc2f8\uc6cc\uc694. \uc624\ub298 \ub4e4\uc5b4\uc628 \uac74 \uc774 \uafb8\ub7ec\ubbf8 \ud558\ub098\uc608\uc694."
                 : L"\uc624\ub298 \uc57d \uc218\ub808\uac00 \ub193\uace0 \uac04 \uac74 \uc774 \uafb8\ub7ec\ubbf8 \ud558\ub098\uc608\uc694. \uc7a5\ud130\uc5d4 \uc544\uce68\ubd80\ud130 \uc904\uc774 \uc130\uace0, \ube44\ud0c8\uc9d1\uc5d0\uc11c\ub294 \uc553\ub294 \uc2dd\uad6c\ub97c \ub450\uace0 \ub098\uc62c \uc0ac\ub78c\uc774 \uc5c6\ub300\uc694.",
             {}});
        dialogue.pages.push_back(
            {note ? L"\uafb8\ub7ec\ubbf8\uc5d0 \ubb36\uc778 \ucabd\uc9c0" : GingilKeeperName,
             L"\uc7a5\ud130\uc5d0\uc11c \ub098\ub204\uba74 \uae30\ub2e4\ub9b0 \uc0ac\ub78c\ub4e4\uc774 \uc624\ub298 \uc57d\uc744 \ubc1b\uc744 \uc218 \uc788\ub2e4. \ube44\ud0c8\uc9d1\uc73c\ub85c \uac00\uc838\uac00\uba74 \uc7a5\ud130\uc5d0 \uc62c \uc218 \uc5c6\ub294 \uc9d1\uc5d0 \uc57d\uc774 \ub2ff\ub294\ub2e4. \ud55c \uacf3\uc5d0 \uc904 \ubaab\ubc16\uc5d0 \uc5c6\ub2e4.",
             {{L"\uc7a5\ud130\uc758 \uc904 \uc120 \uc0ac\ub78c\ub4e4\uc5d0\uac8c \ub098\ub220 \uc900\ub2e4",
               -1,
               DialogueEffect::BringParcelToMarket},
              {L"\uc7a5\ud130\uc5d0 \ub098\uc624\uc9c0 \ubabb\ud558\ub294 \ube44\ud0c8\uc9d1\uc5d0 \uac00\uc838\uac04\ub2e4",
               -1,
               DialogueEffect::BringParcelToHillside},
              {L"\uafb8\ub7ec\ubbf8\ub97c \ub450\uace0 \uac04\ub2e4", -1, DialogueEffect::None}}});
    }

    void World::ChooseGingilDelivery(ActorId source, GingilParcel delivery)
    {
        if (gingilParcel != GingilParcel::Waiting || (source != gingilParcelSite && source != gingilKeeper))
        {
            return;
        }

        gingilParcel = delivery;
        RefreshGingilParcel();
        Event(GingilLocations[size_t(gingilParcel)].report);
    }

    void World::InspectGingilParcel()
    {
        if (gingilParcel == GingilParcel::Waiting)
        {
            BeginGingilParcelDialogue(gingilParcelSite);
            return;
        }
        if (gingilParcel == GingilParcel::ToMarket || gingilParcel == GingilParcel::ToHillside)
        {
            gingilParcel =
                gingilParcel == GingilParcel::ToMarket ? GingilParcel::AtMarket : GingilParcel::AtHillside;
            RefreshGingilParcel();
            Event(GingilLocations[size_t(gingilParcel)].report);
        }
        EndDialogue();
        dialogue.source = gingilParcelSite;
        const auto& location = GingilLocations[size_t(gingilParcel)];
        dialogue.pages.push_back({location.label, location.report, {}});
    }

    Npc* World::NearbyQuestSpeaker()
    {
        if (questStep != MeetMira && questStep != ReportSluice && questStep != HearLedgerAccounts &&
            TrailAftermathTarget() == InvalidActorId)
        {
            return nullptr;
        }
        auto* npc = dynamic_cast<Npc*>(level.Scene().Find(ObjectiveTarget()));
        const Position player = level.Player().WorldPosition();
        return CanHearFrom(npc) && npc->IsVisible() && Distance(player, npc->WorldPosition()) < 1.5f &&
                       level.ClearLine(player, npc->WorldPosition())
                   ? npc
                   : nullptr;
    }

    void World::Talk(ActorId target)
    {
        if (dialogue.Active())
        {
            return;
        }
        UpdateQuest();
        auto* npc = dynamic_cast<Npc*>(level.Scene().Find(target));
        const Position player = level.Player().WorldPosition();
        if (!npc || !npc->IsActive() || !npc->IsVisible() || Distance(player, npc->WorldPosition()) >= 1.5f ||
            !level.ClearLine(player, npc->WorldPosition()))
        {
            level.message =
                L"\ub9d0\uc744 \uac78\ub824\uba74 \uc870\uae08 \ub354 \uac00\uae4c\uc774 \uac00\uc790.";
        }
        else if (npc->health <= 0)
        {
            if (npc->coins == 0 && npc->hides == 0)
            {
                level.message =
                    L"\ucc59\uae38 \ub9cc\ud55c \uac83\uc740 \ub0a8\uc544 \uc788\uc9c0 \uc54a\ub2e4.";
                level.messageTime = 5;
                return;
            }
            level.stats.coins += npc->coins;
            level.stats.hides += npc->hides;
            npc->coins = npc->hides = 0;
            Witness(level.Player().Id(), npc->WorldPosition(), -4, -1);
            level.message =
                L"\ub0a8\uaca8\uc9c4 \uc8fc\uba38\ub2c8\ub97c \ucc59\uacbc\ub2e4. \uc774 \uad11\uacbd\uc744 \ubcf8 \uc0ac\ub78c\uc740 \uae30\uc5b5\ud560 \uac83\uc774\ub2e4.";
        }
        else if (target == TrailAftermathTarget())
        {
            BeginTrailAftermathDialogue(target);
            return;
        }
        else if (target == gingilKeeper && gingilParcel == GingilParcel::Waiting && CanHearFrom(npc) &&
                 Distance(npc->WorldPosition(), level.Scene().Get(gingilParcelSite).WorldPosition()) < 6)
        {
            BeginGingilParcelDialogue(target);
            return;
        }
        else
        {
            BeginDialogue(npc);
            return;
        }
        level.messageTime = 8;
    }

    void World::InteractSite(ActorId target)
    {
        if (dialogue.Active())
        {
            return;
        }
        UpdateQuest();
        if (!CanInspect(target))
        {
            Event(
                L"F\ub294 \uc870\uc0ac\ud560 \ub300\uc0c1 \uac00\uae4c\uc774\uc5d0\uc11c \ub204\ub974\uc790.");
            return;
        }
        if (target == TrailAftermathTarget())
        {
            BeginTrailAftermathDialogue(target);
            return;
        }
        if (target == gingilParcelSite)
        {
            InspectGingilParcel();
            return;
        }
        if (target == ledgerAftermathSite)
        {
            const auto& visit = LedgerAftermathFor(recordChoice);
            EndDialogue();
            dialogue.source = target;
            dialogue.pages.push_back({visit.label, visit.notice, {}});
            return;
        }
        if (target == sites[2])
        {
            if (questStep <= DeliverHides)
            {
                BeginHideJob();
                return;
            }
            if (questStep == HearLedgerAccounts)
            {
                if (ObjectiveTarget() == sites[2])
                {
                    BeginDialogue(nullptr);
                }
                else
                {
                    Event(
                        L"\uc7a5\ubd80\uc758 \uc774\ub984\uc744 \uc54c\uc544\ubcfc \uc0ac\ub78c\uc5d0\uac8c \ubb3c\uc5b4\ubcf4\uc790. \ub2e4\uc74c \uc774\uc57c\uae30\ub294 \uae08\ube5b \ud45c\uc2dc\ub97c \ub530\ub77c\uac00\uba74 \ub41c\ub2e4.");
                }
                return;
            }
            if (questStep == MeetMira || questStep == ReportSluice)
            {
                if (ObjectiveTarget() == sites[2])
                {
                    BeginDialogue(nullptr);
                }
                else
                {
                    Event(
                        L"\uae08\ube5b \ud45c\uc2dd\uc744 \ub530\ub77c \ubbf8\ub77c\uc5d0\uac8c \uac00\uc11c E\ub85c \ub9d0\uc744 \uac78\uc790.");
                }
                return;
            }
        }

        if (questStep == InspectDrain && target == sites[0])
        {
            drainInspected = true;
            level.Scene().Get(ledger).SetVisible(true);
            level.Scene().Get(key).SetVisible(true);
            Event(
                L"\ub3cc\uc744 \ub4e4\ucd94\ub2c8 \ub0a1\uc740 \ud654\ubb3c \uc0c1\uc790\uac00 \ub098\uc654\ub2e4. \ub69c\uaed1\uc5d0 \ubc30 \ubb38\uc591\uc774 \uc0c8\uaca8\uc838 \uc788\ub2e4. \uc548\uc5d0\ub294 \uc774\ub984\uc744 \uc801\uc740 \uc7a5\ubd80\uc640 \uc1e0 \uc5f4\uc1e0\uac00 \uc788\ub2e4.");
            UpdateQuest();
            return;
        }
        if (target == ledger || target == key)
        {
            Transfer(target, level.Player().Id());
            if (target == ledger)
            {
                recoveredLedger = true;
                ReactToPlayer(
                    L"\uc7a5\ubd80\uc5d0 \uc0ac\ub78c\ub4e4\uc758 \uc774\ub984\uc774 \ube7c\uace1\ud558\ub2e4. \uc5f4\uc1e0\ub3c4 \ucc59\uaca8 \uc7a5\ud130\ub85c \ub3cc\uc544\uac00\uc790.");
            }
            else
            {
                recoveredKey = true;
                ReactToPlayer(
                    L"\uc5f4\uc1e0\uc5d0 \uc61b \uc218\ubb38\uacfc \uac19\uc740 \ubb38\uc591\uc774 \uc0c8\uaca8\uc838 \uc788\ub2e4. \uc9c1\uc811 \uc5f4\uac70\ub098 \uc218\ub9ac\uacf5\uc5d0\uac8c \ub9e1\uae38 \uc218 \uc788\ub2e4.");
            }
            UpdateQuest();
            return;
        }
        if (target == sites[1])
        {
            if (!drainInspected)
            {
                Event(
                    L"\ub0a1\uc740 \uc218\ubb38\uc774 \uc7a0\uaca8 \uc788\ub2e4. \ub2f9\uc7a5 \uc5f4 \ubc29\ubc95\uc740 \uc5c6\uc5b4 \ubcf4\uc778\ub2e4.");
            }
            else if (gateOpen)
            {
                Event(
                    L"\uc218\ubb38\uc740 \uc774\ubbf8 \uc5f4\ub824 \uc788\ub2e4. \ubb3c\uc740 \ube60\uc84c\uc9c0\ub9cc \ubd09\uc778\ub41c \uad6c\uc5ed\uc744 \ub450\uace0 \ub2e4\ud23c\uc774 \uc2dc\uc791\ub410\ub2e4.");
            }
            else if (Holder(key) == level.Player().Id())
            {
                OpenGate(nullptr);
            }
            else
            {
                Event(
                    L"\uc218\ubb38\uc774 \uc7a0\uaca8 \uc788\ub2e4. \ubc30\uc218\ub85c\uc5d0\uc11c \ub098\uc628 \uc5f4\uc1e0\uac00 \ud544\uc694\ud558\ub2e4.");
            }
            return;
        }
        if (target == sites[0])
        {
            Event(
                !drainInspected
                    ? L"\ubb34\ub108\uc9c4 \ub3cc \ud2c8\uc73c\ub85c \ubb3c\uc774 \uace0\uc5ec \uc788\ub2e4. \uc7a5\ud130 \uc77c\uc744 \ub9c8\uce58\uace0 \ubbf8\ub77c\uc5d0\uac8c \uc774\uacf3 \uc0ac\uc815\uc744 \ub4e4\uc5b4\ubcf4\uc790."
                : controlled
                    ? L"\ud56d\ub9cc\uccad\uc774 \uc785\uad6c\ub97c \uc9c0\ud0a8\ub2e4. \uc606\uae38\uc740 \uc5f4\ub824 \uc788\uc9c0\ub9cc \ub208\uc5d0 \ub744\uba74 \uc758\uc2ec\uc744 \uc0b4 \uac83\uc774\ub2e4."
                    : L"\ubb3c \uc544\ub798 \uc788\ub358 \uc61b \ud654\ubb3c\uc774 \ub4dc\ub7ec\ub0ac\ub2e4. \ub204\uad70\uac00 \uba3c\uc800 \ucc59\uae30\uba74 \uc8fc\uc778\uc740 \ub2ec\ub77c\uc9c8 \uac83\uc774\ub2e4.");
            return;
        }
        if (target == sites[2])
        {
            if (!copied && Holder(ledger) == level.Player().Id())
            {
                copied = true;
                ReactToPlayer(
                    L"\uc0ac\ubcf8\uc744 \ub9cc\ub4e4\uc5c8\ub2e4. '\ub3c4\ud558, \uc57d \ub450 \ucca9, \ubcf4\uc99d\uc778 \uc625\ubd84.' \uba3c\uc800 \ub3c4\uc724\uc5d0\uac8c \uc774 \uc774\ub984\uc744 \uc544\ub294\uc9c0 \ubb3c\uc5b4\ubcf4\uc790.");
                UpdateQuest();
            }
            else if (questStep == DecideLedger)
            {
                Event(
                    L"\ub124 \uc0ac\ub78c\uc758 \uc774\uc57c\uae30\ub97c \ub4e4\uc5c8\ub2e4. J\uc5d0\uc11c \ub0b4\uc6a9\uc744 \ub2e4\uc2dc \uc77d\uace0, H\uc5d0\uc11c \uc120\ud0dd\uc5d0 \ub530\ub978 \uacb0\uacfc\ub97c \ube44\uad50\ud560 \uc218 \uc788\ub2e4.");
            }
            else
            {
                Event(
                    L"\uc870\ud569 \uc0ac\ubb34\uc18c\uc640 \uc7a5\ud130. T\ub85c \uac00\uc8fd\uc744 \ud314\uac70\ub098 \uc57d\uc744 \uc0ac\uace0, \uc7a5\ubd80\ub97c \uac00\uc9c4 \ucc44 F\ub85c \uc0ac\ubcf8\uc744 \ub0a8\uae38 \uc218 \uc788\ub2e4.");
            }
            return;
        }
        const auto& landmark = static_cast<const Landmark&>(level.Scene().Get(target));
        const bool postedNotice =
            landmark.site == TrailStops[TrailClueCount].site && trailNotice != TrailNotice::None;
        if ((returned && landmark.Id() == ObjectiveTarget()) || postedNotice)
        {
            BeginTrailDialogue(landmark);
            return;
        }
        Event(
            landmark.label +
            (landmark.site == 7
                 ? L"\u00b7 \ubcf5\uba74\uc744 \uc4f4 \uc57d\ud0c8\uc790\ub4e4\uc758 \uac70\uc810\uc774\ub2e4. \ub9c8\uc744\uacfc\ub294 \uba40\ub9ac \ub5a8\uc5b4\uc838 \uc788\ub2e4."
                 : L"\u00b7 \uc774 \uae38\uc744 \ub530\ub77c \ub2e4\uc74c \uac70\uc810\uc73c\ub85c \uac08 \uc218 \uc788\ub2e4."));
    }

    void World::Reveal()
    {
        if (dialogue.Active() || trade.Active())
        {
            return;
        }
        if (!drainInspected)
        {
            Event(
                L"\uc544\uc9c1 \uc7a5\ud130\uc5d0 \uc54c\ub9b4 \uc18c\uc2dd\uc774 \uc5c6\ub2e4. \uae08\ube5b \ud45c\uc2dd\uc758 \uc77c\uac10\ubd80\ud130 \uc0b4\ud3b4\ubcf4\uc790.");
        }
        else if (recordChoice != RecordChoice::Undecided)
        {
            Event(
                L"\uc7a5\ubd80\uc758 \ucc98\ubd84\uc740 \uc774\ubbf8 \uc815\ud588\ub2e4. J\ub97c \uc5f4\uba74 \uadf8 \uacb0\uc815\uacfc \uc9c0\uae08 \ud574\uc57c \ud560 \uc77c\uc744 \ubcfc \uc218 \uc788\ub2e4.");
        }
        else if (WorldLayout::MarketAt(level.Player().WorldPosition()) != 0)
        {
            Event(
                L"\uc7a5\ubd80\ub97c \uacf5\uac1c\ud558\ub824\uba74 \uc0ac\ub78c\ub4e4\uc774 \ubaa8\uc778 \uc7a5\ud130\ub85c \ub3cc\uc544\uac00\uc790.");
        }
        else if (!copied)
        {
            Event(
                L"\uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0\uc11c F\ub85c \uc0ac\ubcf8\uc744 \uba3c\uc800 \ub0a8\uae30\uc790. \uacf5\uac1c\ub420 \uc774\ub984\uacfc \ucc45\uc784\uc744 \ub2e4\uc2dc \ud655\uc778\ud560 \uc2dc\uac04\uc774\ub2e4.");
        }
        else if (!ledgerAccountsHeard.all())
        {
            Event(
                L"\uacf5\uac1c\ub97c \uc815\ud558\uae30 \uc804\uc5d0 \uc7a5\ubd80\uc758 \uc774\ub984\uc744 \uc544\ub294 \uc0ac\ub78c\ub4e4\uc744 \ub9cc\ub098\uc790. J\uc5d0\uc11c \ub4e4\uc740 \uc774\uc57c\uae30\ub97c \ubcfc \uc218 \uc788\ub2e4.");
        }
        else
        {
            dialogue.source = sites[2];
            dialogue.pages = {
                {L"\uc7a5\ubd80 \uacf5\uac1c \ud655\uc778",
                 L"\uc0ac\ubcf8\uc5d0\ub294 \ub3c4\ud558\uac00 \uc57d \ub450 \ucca9\uc744 \ubc1b\uc544 \uac14\uace0 \uc625\ubd84\uc774 \ubcf4\uc99d\uc744 \uc130\ub2e4\uace0 \uc801\ud600 \uc788\ub2e4. \uc774\ub984\uc774 \uc54c\ub824\uc9c0\uba74 \ub3c4\uc724\uc740 \ub3d9\uc0dd\uc758 \ud589\ubc29\uc744 \ubb3c\uc744 \uc218 \uc788\uace0, \uc625\ubd84\uc740 \uc57d\uc744 \uc228\uacbc\ub2e4\ub294 \uc758\uc2ec\uc744 \ubc1b\uc744 \uc218 \uc788\ub2e4.",
                 {{L"\uc7a5\ud130 \uc0ac\ub78c\ub4e4\uc5d0\uac8c \uc7a5\ubd80 \uc0ac\ubcf8\uc744 \uacf5\uac1c\ud55c\ub2e4",
                   -1,
                   DialogueEffect::PublishLedger},
                  {L"\uc0ac\ubcf8\uc744 \ub36e\uace0 \uacb0\uc815\uc744 \ubbf8\ub8ec\ub2e4",
                   -1,
                   DialogueEffect::None}}}};
            dialogue.page = 0;
        }
    }

    std::wstring World::AreaName() const
    {
        Position hero = level.Player().WorldPosition();
        int village = WorldLayout::VillageAt(hero);
        if (village >= 0)
        {
            return std::wstring(WorldLayout::VillageName(village)) +
                   L" \u00b7 \ub9c8\uc744 \ubcf4\ud638 \uad6c\uc5ed";
        }
        if (Distance(hero, WorldLayout::RaiderCamp()) < WorldLayout::RaiderTerritoryRadius + 8)
        {
            return L"\ubd89\uc740\uace8 \u00b7 \ubcf5\uba74 \uc57d\ud0c8\uc790\uc758 \uc601\uc5ed, \uc8fc\uba38\ub2c8\uc640 \uccb4\ub825\uc744 \uc0b4\ud53c\uc790";
        }
        if (Distance(hero, WorldLayout::HunterCamp()) < 16)
        {
            return L"\uc194\ubc14\ub78c \uc232 \u00b7 \uc0ac\ub0e5\uafbc\ub4e4\uc758 \uac70\uc810";
        }
        if (Distance(hero, WorldLayout::Waystation()) < 12)
        {
            return L"\uae34\uae38 \uc8fc\ub9c9 \u00b7 \ubb34\uc5f0\ud56d\uacfc \uba3c \uc0b0\uae38\uc744 \uc787\ub294 \uc27c\ud130";
        }
        if (Distance(hero, WorldLayout::OldShrine()) < 12)
        {
            return L"\uc61b \uc0b0\uc0ac \u00b7 \ubd89\uc740\uace8\ub85c \uc774\uc5b4\uc9c0\ub294 \uc624\ub798\ub41c \uc0b0\uae38";
        }
        return L"\ud574\ub3d9\uad6d \uc678\uacfd \u00b7 \ud070\uae38\uc744 \ub530\ub77c \uc232\uacfc \ud638\uc218, \uba3c \uac70\uc810\uc744 \ucc3e\uc544\ubcf4\uc790";
    }

    std::wstring World::Clock() const
    {
        int time = int(minutes);
        int hour = time % 1440 / 60, minute = time % 60;
        return std::to_wstring(time / 1440 + 1) + L"\uc77c " + (hour < 10 ? L"0" : L"") +
               std::to_wstring(hour) + L":" + (minute < 10 ? L"0" : L"") + std::to_wstring(minute);
    }

    std::wstring World::Status() const
    {
        if (!drainInspected)
        {
            return Clock() + (hideJob == HideJob::Delivered
                                  ? L"  \ubb34\uc5f0\ud56d \uace8\ubaa9 \uc870\uc0ac"
                                  : L"  \uac00\uc8fd \ub0a9\ud488 " + std::to_wstring(level.stats.hides) +
                                        L"/" + std::to_wstring(HideOrder));
        }

        auto owner = [&](ActorId artifact)
        {
            ActorId holder = Holder(artifact);
            if (!holder)
            {
                return std::wstring(L"\ud604\uc7a5");
            }
            if (holder == level.Player().Id())
            {
                return std::wstring(L"\ub098");
            }
            const auto* npc = dynamic_cast<const Npc*>(level.Scene().Find(holder));
            return npc ? npc->name : std::wstring(L"\uc54c \uc218 \uc5c6\uc74c");
        };
        return Clock() + L"  \uc7a5\ubd80: " + owner(ledger) + L"  \uc5f4\uc1e0: " + owner(key) +
               L"  \uce68\uc218 " + std::to_wstring(flood) + L"%";
    }

    std::vector<std::wstring> World::Journal() const
    {
        std::vector<std::wstring> lines;
        if (!drainInspected)
        {
            lines = {hideJob == HideJob::Delivered
                         ? L"\uc758\ub8b0 \u00b7 \ubb3c\uc5d0 \uc7a0\uae34 \uace8\ubaa9"
                         : L"\uc77c\uac10 \u00b7 \uc57d \uc0c1\uc790\ub97c \ubb36\uc744 \uac00\uc8fd",
                     Objective(),
                     Guide().reason,
                     ObjectiveHint(),
                     Status()};
        }
        else
        {
            lines = {returned ? L"\uc758\ub8b0: \uc218\ub808\uac00 \uc9c0\ub098\uac04 \uae38"
                              : L"\uc758\ub8b0: \ubb3c\uae38 \uc544\ub798\uc758 \uc774\ub984\ub4e4",
                     Objective(),
                     ObjectiveHint()};
            if (trailAftermathStep == TrailAftermathStepCount)
            {
                lines.push_back(L"1\uc7a5 \uc644\ub8cc \u00b7 " + std::wstring(ChapterTitle));
                lines.push_back(ChapterSummary());
            }
            else
            {
                lines.push_back(L"\ub0b4 \uc120\ud0dd\uc758 \uacb0\uacfc: " + Consequence());
            }
            lines.push_back(Status());
        }
        if (returned)
        {
            const auto& visit = LedgerAftermathFor(recordChoice);
            lines.push_back(L"\ubb34\uc5f0\ud56d \u00b7 " + std::wstring(visit.label));
            lines.push_back(visit.directions);
            lines.push_back(L"\uc218\uc9d1\ud55c \ub2e8\uc11c " + std::to_wstring(trailClues) + L"/" +
                            std::to_wstring(TrailClueCount));
            if (trailAftermathStep < TrailAftermathStepCount)
            {
                lines.push_back(Guide().reason);
            }
            for (size_t i = 0; i < trailClues; ++i)
            {
                lines.push_back(std::wstring(TrailStops[i].speaker) + L" \u00b7 " + TrailStops[i].text);
            }
        }
        if (copied)
        {
            lines.push_back(
                L"\uc7a5\ubd80 \ud55c \uc904 \u00b7 \ub3c4\ud558 / \uc57d \ub450 \ucca9 / \ubcf4\uc99d\uc778 \uc625\ubd84");
            for (size_t i = 0; i < std::size(LedgerAccounts); ++i)
            {
                if (ledgerAccountsHeard[i])
                {
                    lines.push_back(LedgerAccounts[i].journal);
                }
            }
        }
        if (gingilParcel != GingilParcel::Waiting)
        {
            lines.push_back(L"\uae34\uae38 \u00b7 \ubcf5\ub840\uc758 \uc57d \uafb8\ub7ec\ubbf8");
            lines.push_back(GingilLocations[size_t(gingilParcel)].report);
        }
        if (!history.empty())
        {
            lines.push_back(L"\ucd5c\uadfc \uc0ac\uac74");
            lines.insert(lines.end(), history.begin(), history.end());
        }
        return lines;
    }

    void World::Log()
    {
        if (Perf::Profiler::Get().Enabled())
        {
            Perf::Profiler::Get().WorldSnapshot(SnapshotJson());
        }
    }

    std::string World::SnapshotJson() const
    {
        Perf::Scope scope(Perf::Cpu::WorldSnapshot);
        const auto& scene = static_cast<const Level::FirstLevel&>(level).Scene();
        std::vector<const Npc*> npcs;
        for (ActorId id : scene.FindByKind(ActorKind::Npc, false))
        {
            if (const auto* npc = dynamic_cast<const Npc*>(scene.Find(id)))
            {
                npcs.push_back(npc);
            }
        }
        Perf::Count(Perf::Counter::WorldSnapshotNpcs, npcs.size());
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::fixed << std::setprecision(2) << "{\"seed\":" << level.seed
            << ",\"world_minute\":" << minutes << ",\"map_size_tiles\":" << Level::MapSize
            << ",\"player_actor_id\":" << level.Player().Id() << ",\"quest_step\":" << questStep
            << ",\"record_choice\":" << int(recordChoice)
            << ",\"quest_target_actor_id\":" << ObjectiveTarget()
            << ",\"ledger_accounts_heard\":" << ledgerAccountsHeard.count()
            << ",\"quest_briefed\":" << (briefed ? "true" : "false")
            << ",\"quest_ledger_recovered\":" << (recoveredLedger ? "true" : "false")
            << ",\"quest_key_recovered\":" << (recoveredKey ? "true" : "false")
            << ",\"quest_returned\":" << (returned ? "true" : "false")
            << ",\"hunter_camp_discovered\":" << (trailClues > 0 ? "true" : "false")
            << ",\"trail_clues\":" << trailClues << ",\"trail_notice\":\""
            << (trailNotice == TrailNotice::Names   ? "names"
                : trailNotice == TrailNotice::Route ? "route"
                                                    : "none")
            << "\""
            << ",\"player_coins\":" << level.stats.coins << ",\"player_health\":" << level.stats.health
            << ",\"player_hides\":" << level.stats.hides << ",\"player_potions\":" << level.stats.potions
            << ",\"ledger_holder_actor_id\":" << Holder(ledger) << ",\"key_holder_actor_id\":" << Holder(key)
            << ",\"gate_open\":" << (gateOpen ? "true" : "false")
            << ",\"ledger_published\":" << (published ? "true" : "false")
            << ",\"player_has_copy\":" << (copied ? "true" : "false")
            << ",\"ledger_water_damaged\":" << (ledgerWet ? "true" : "false")
            << ",\"drain_controlled\":" << (controlled ? "true" : "false")
            << ",\"drain_repaired\":" << (repaired ? "true" : "false") << ",\"flood_percent\":" << flood
            << ",\"faction_trust\":[";
        for (size_t i = 0; i < trust.size(); ++i)
        {
            out << (i ? "," : "") << trust[i];
        }
        out << "],\"npcs\":[";
        bool comma = false;
        for (const Npc* npc : npcs)
        {
            Position p = npc->WorldPosition();
            out << (comma ? "," : "") << "{\"actor_id\":" << npc->Id()
                << ",\"definition_id\":" << npc->variant << ",\"name\":" << JsonWide(npc->name)
                << ",\"dialogue\":" << JsonWide(npc->line) << ",\"faction\":" << npc->faction
                << ",\"active\":" << (npc->IsActive() ? "true" : "false")
                << ",\"alive\":" << (npc->health > 0 ? "true" : "false") << ",\"home_settlement_id\":\""
                << SettlementId(npc->homeVillage) << "\",\"current_settlement_id\":\""
                << SettlementId(SettlementAt(p)) << "\",\"job\":\"" << JobKey(npc->job) << "\",\"action\":\""
                << ActionKey(npc->action) << "\",\"health\":" << npc->health << ",\"combat_phase\":\""
                << (npc->attackTime >= CharacterPresentation::NpcAttackWindup ? "recovery"
                    : npc->attackTime >= 0                                    ? "windup"
                    : IsCombatAction(npc->action)                             ? "pursuit"
                                                                              : "idle")
                << "\",\"combat_target_actor_id\":"
                << (IsCombatAction(npc->action) ? npc->target : InvalidActorId)
                << ",\"max_health\":" << npc->maxHealth << ",\"coins\":" << npc->coins
                << ",\"hides\":" << npc->hides << ",\"food\":" << npc->food
                << ",\"enlightenment\":" << npc->enlightenment << ",\"experience\":" << npc->experience
                << ",\"affinity\":" << npc->affinity << ",\"witnessed_karma\":" << npc->karma
                << ",\"knowledge_mask\":" << npc->knowledge << ",\"appearance_id\":" << npc->appearance
                << ",\"is_courier\":" << (npc->courier ? "true" : "false")
                << ",\"travel_destination_settlement_id\":\"" << SettlementId(npc->travelVillage) << "\""
                << ",\"last_rumor_sender_actor_id\":" << npc->lastRumorSender
                << ",\"last_rumor_world_minute\":" << npc->lastRumorMinute
                << ",\"rumor_messages_received\":" << npc->rumorsReceived
                << ",\"raid_weight\":" << npc->raidWeight
                << ",\"raid_cooldown_seconds\":" << npc->raidCooldown << ",\"home_x\":" << npc->home.x
                << ",\"home_y\":" << npc->home.y
                << ",\"known_ledger_holder_actor_id\":" << npc->knownLedgerHolder
                << ",\"has_ledger_copy\":" << (npc->ledgerCopy ? "true" : "false")
                << ",\"health_weight\":" << npc->healthWeight << ",\"wealth_weight\":" << npc->wealthWeight
                << ",\"enlightenment_weight\":" << npc->enlightenmentWeight
                << ",\"target_actor_id\":" << npc->target << ",\"world_x\":" << p.x << ",\"world_y\":" << p.y
                << ",\"destination_x\":" << npc->destination.x << ",\"destination_y\":" << npc->destination.y
                << ",\"path_remaining_waypoints\":"
                << (npc->waypoint < npc->path.size() ? npc->path.size() - npc->waypoint : 0) << "}";
            comma = true;
        }
        int aliveNpcs = 0;
        for (const Npc* npc : npcs)
        {
            aliveNpcs += npc->health > 0 ? 1 : 0;
        }
        int monstersTotal = 0, monstersAlive = 0;
        std::array<int, 3> monstersByKind{};
        for (ActorId id : scene.FindByKind(ActorKind::Enemy, false))
        {
            if (const auto* enemy = dynamic_cast<const Level::Enemy*>(scene.Find(id)))
            {
                ++monstersTotal;
                if (enemy->health > 0 && enemy->IsActive())
                {
                    ++monstersAlive;
                    if (enemy->kind >= 0 && enemy->kind < int(monstersByKind.size()))
                    {
                        ++monstersByKind[size_t(enemy->kind)];
                    }
                }
            }
        }
        out << "],\"counts\":{\"villages_total\":" << WorldLayout::VillageCount
            << ",\"npcs_per_village_target\":" << WorldLayout::NpcsPerVillage
            << ",\"monsters_target\":" << WorldLayout::MonsterCount << ",\"npcs_total\":" << npcs.size()
            << ",\"npcs_alive\":" << aliveNpcs << ",\"npcs_dead\":" << npcs.size() - size_t(aliveNpcs)
            << ",\"monsters_total\":" << monstersTotal << ",\"monsters_alive\":" << monstersAlive
            << ",\"monsters_dead_or_inactive\":" << monstersTotal - monstersAlive
            << ",\"monsters_alive_by_kind\":[" << monstersByKind[0] << ',' << monstersByKind[1] << ','
            << monstersByKind[2] << "]},\"settlements\":[";
        const auto& places = Settlements();
        for (size_t i = 0; i < places.size(); ++i)
        {
            const auto& place = places[i];
            int residents = 0, deadResidents = 0, present = 0, visitors = 0;
            int wounded = 0, conflicts = 0, trading = 0, wealth = 0, health = 0, maxHealth = 0;
            int ledgerKnown = 0, plansKnown = 0, publishedKnown = 0, localNews = 0;
            std::array<int, 4> factions{};
            std::array<double, 4> weights{}; // health, wealth, enlightenment, raid
            for (const Npc* npc : npcs)
            {
                bool home = npc->homeVillage == int(i);
                bool here = SettlementAt(npc->WorldPosition()) == int(i);
                if (home && npc->health <= 0)
                {
                    ++deadResidents;
                }
                if (npc->health <= 0)
                {
                    continue;
                }
                if (here)
                {
                    ++present;
                    visitors += home ? 0 : 1;
                    wounded += npc->health < npc->maxHealth / 2 ? 1 : 0;
                    conflicts += npc->action == Action::Raid || npc->action == Action::Defend ? 1 : 0;
                    trading += npc->action == Action::Trade ? 1 : 0;
                    localNews += (npc->knowledge & Knowledge::Published) ? 1 : 0;
                }
                if (!home)
                {
                    continue;
                }
                ++residents;
                wealth += npc->coins;
                health += npc->health;
                maxHealth += npc->maxHealth;
                ledgerKnown += (npc->knowledge & Knowledge::Ledger) ? 1 : 0;
                plansKnown += (npc->knowledge & Knowledge::Plans) ? 1 : 0;
                publishedKnown += (npc->knowledge & Knowledge::Published) ? 1 : 0;
                if (npc->faction >= 0 && npc->faction < int(factions.size()))
                {
                    ++factions[size_t(npc->faction)];
                }
                weights[0] += npc->healthWeight;
                weights[1] += npc->wealthWeight;
                weights[2] += npc->enlightenmentWeight;
                weights[3] += npc->raidWeight;
            }
            const char* mood = MoodKeys[VillageMood(int(i), npcs)];
            size_t dominant = 0;
            for (size_t w = 1; w < weights.size(); ++w)
            {
                if (weights[w] > weights[dominant])
                {
                    dominant = w;
                }
            }
            const char* tendencies[] = {"survival", "wealth", "enlightenment", "raiding"};
            out << (i ? "," : "") << "{\"id\":\"" << place.id << "\",\"name\":" << JsonWide(place.name)
                << ",\"kind\":\"" << place.kind << "\",\"world_x\":" << place.center.x
                << ",\"world_y\":" << place.center.y << ",\"radius_tiles\":" << place.radius
                << ",\"population\":" << residents << ",\"dead_residents\":" << deadResidents
                << ",\"npcs_present\":" << present << ",\"visitors\":" << visitors
                << ",\"wealth_coins\":" << wealth << ",\"health_total\":" << health
                << ",\"max_health_total\":" << maxHealth << ",\"wounded_present\":" << wounded
                << ",\"conflicts_present\":" << conflicts << ",\"trading_present\":" << trading
                << ",\"mood\":\"" << mood << "\",\"mood_source\":\"derived_from_live_state\""
                << ",\"flood_percent\":" << (i == 0 ? flood : 0) << ",\"tendency\":\""
                << (residents ? tendencies[dominant] : "none")
                << "\",\"goal_weight_totals\":{\"health\":" << weights[0] << ",\"wealth\":" << weights[1]
                << ",\"enlightenment\":" << weights[2] << ",\"raid\":" << weights[3]
                << "},\"rumors\":{\"ledger_known\":" << ledgerKnown << ",\"plans_known\":" << plansKnown
                << ",\"published_known\":" << publishedKnown << ",\"published_present\":" << localNews
                << "},\"rumor_deliveries\":" << villageStatistics[i].rumorDeliveries
                << ",\"faction_population\":[" << factions[0] << ',' << factions[1] << ',' << factions[2]
                << ',' << factions[3] << "]"
                << ",\"mood_statistics\":{\"sample_interval_seconds\":1,\"observed_seconds\":"
                << villageStatistics[i].observedSeconds << ",\"seconds\":{";
            for (size_t m = 0; m < villageStatistics[i].moodSeconds.size(); ++m)
            {
                out << (m ? "," : "") << '"' << MoodKeys[m] << "\":" << villageStatistics[i].moodSeconds[m];
            }
            out << "},\"percent\":{";
            for (size_t m = 0; m < villageStatistics[i].moodSeconds.size(); ++m)
            {
                double observed = villageStatistics[i].observedSeconds;
                out << (m ? "," : "") << '"' << MoodKeys[m]
                    << "\":" << (observed > 0 ? villageStatistics[i].moodSeconds[m] * 100 / observed : 0);
            }
            out << "}}}";
        }
        out << "],\"objective\":" << JsonWide(Objective()) << ",\"consequence\":" << JsonWide(Consequence())
            << ",\"clock\":" << JsonWide(Clock()) << ",\"recent_events\":[";
        bool eventComma = false;
        for (const auto& event : history)
        {
            out << (eventComma ? "," : "") << JsonWide(event);
            eventComma = true;
        }
        out << "]}";
        return out.str();
    }
} // namespace Harbor

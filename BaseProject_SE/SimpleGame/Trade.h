#pragma once

#include "WorldLayout.h"
#include <algorithm>
#include <iterator>
#include <limits>
#include <string>

namespace Harbor
{
    enum class TradeAction
    {
        BuyPotion,
        SellHide,
        BuyMeal,
        BuyLedger,
        SellLedger,
        GiveKey
    };

    struct TradeOffer
    {
        TradeAction action = TradeAction::BuyPotion;
        std::wstring name;
        std::wstring description;
        std::wstring unavailable;
        int price = 0;
        int stock = 0;
        int maximum = 0;
        int healing = 0;
    };

    struct MarketGoods
    {
        int potionPrice;
        int hidePrice;
        int mealPrice;
        int mealHealing;
        const wchar_t* meal;
        const wchar_t* description;
    };

    inline constexpr MarketGoods VillageMarketGoods[] = {
        {8,
         6,
         4,
         35,
         L"\ubb34\uc5f0\ud56d \uad6d\ubc25",
         L"\ud3ec\uad6c\ub85c \ubb3c\uc790\uac00 \ub4e4\uc5b4\uc624\ub294 \uc7a5\ud130"},
        {9,
         5,
         5,
         40,
         L"\uc194\ubc14\ub78c \ubc84\uc12f\uad6d",
         L"\uc0ac\ub0e5\uafbc\uc774 \ubaa8\uc774\ub294 \uc232 \uc7a5\ud130"},
        {10,
         9,
         5,
         35,
         L"\uae34\uae38 \uc7a5\ud130\uad6d",
         L"\uc218\ub808\uafbc\ub4e4\uc774 \uac00\uc8fd\uc744 \ucc3e\ub294 \uacf3"},
        {6,
         6,
         4,
         30,
         L"\uc740\uc194 \uc57d\ucd08\uc8fd",
         L"\uc57d\ucd08\ub97c \ub9d0\ub824 \uc57d\uc744 \uc9d3\ub294 \uacf3"},
        {9,
         7,
         4,
         50,
         L"\ub4e4\uc0d8 \ub4e4\uae68\uc8fd",
         L"\ub4e4\uae68\uc640 \uace1\uc2dd\uc774 \ub109\ub109\ud55c \uacf3"},
    };
    static_assert(std::size(VillageMarketGoods) == WorldLayout::VillageCount);

    struct TradeSession
    {
        ActorId partner = InvalidActorId;
        std::wstring message;

        bool Active() const
        {
            return partner != InvalidActorId;
        }
    };

    inline bool IsSale(TradeAction action)
    {
        return action == TradeAction::SellHide || action == TradeAction::SellLedger;
    }

    inline bool NeedsTradeConfirmation(TradeAction action)
    {
        return action == TradeAction::SellLedger || action == TradeAction::GiveKey;
    }

    inline int TransferLimit(int wallet, int stock, int price, int owned, int recipientWallet)
    {
        if (wallet < 0 || stock <= 0 || price <= 0 || owned < 0 || recipientWallet < 0)
        {
            return 0;
        }
        constexpr int maximum = (std::numeric_limits<int>::max)();
        return (std::min)({stock, wallet / price, maximum - owned, (maximum - recipientWallet) / price});
    }
} // namespace Harbor

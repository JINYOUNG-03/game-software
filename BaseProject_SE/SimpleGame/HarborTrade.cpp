#include "stdafx.h"
#include "HarborWorld.h"
#include "Profiler.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace Harbor
{
    namespace
    {
        constexpr float TradeDistance = 1.5f;

        bool IsShopkeeper(const Npc& npc)
        {
            return npc.job == Job::Merchant || npc.job == Job::Broker;
        }
    } // namespace

    bool World::CanTradeWith(const Npc& npc) const
    {
        const Position hero = level.Player().WorldPosition(), partner = npc.WorldPosition();
        return npc.IsActive() && npc.IsVisible() && npc.health > 0 && npc.affinity >= -20 &&
               npc.threatTime <= 0 && npc.attackTime < 0 &&
               std::hypot(hero.x - partner.x, hero.y - partner.y) < TradeDistance &&
               (IsShopkeeper(npc) || npc.job == Job::Resident || HasLedgerSaleOffer(npc) ||
                HasKeyHandoffOffer(npc)) &&
               level.ClearLine(hero, partner) && WorldLayout::ShareMarket(hero, partner);
    }

    bool World::HasLedgerSaleOffer(const Npc& npc) const
    {
        return Holder(ledger) == level.Player().Id() && (npc.variant == 2 || npc.variant == 3) &&
               recordChoice == RecordChoice::Undecided;
    }

    bool World::HasKeyHandoffOffer(const Npc& npc) const
    {
        return Holder(key) == level.Player().Id() && (npc.job == Job::Engineer || npc.job == Job::Apprentice);
    }

    const Npc* World::NearbyTrader() const
    {
        const Position hero = level.Player().WorldPosition();
        if (WorldLayout::MarketAt(hero) < 0)
        {
            return nullptr;
        }

        const Npc* result = nullptr;
        float closest = TradeDistance;
        for (const Npc* npc : level.Scene().Actors<Npc>(ActorKind::Npc))
        {
            const Position partner = npc->WorldPosition();
            const float distance = std::hypot(hero.x - partner.x, hero.y - partner.y);
            if (distance < closest && CanTradeWith(*npc))
            {
                result = npc;
                closest = distance;
            }
        }
        return result;
    }

    void World::Trade(ActorId target)
    {
        Perf::Scope scope(Perf::Cpu::NpcTrade);
        if (trade.Active() || dialogue.Active())
        {
            return;
        }
        const auto* npc = dynamic_cast<const Npc*>(level.Scene().Find(target));
        if (!npc || !CanTradeWith(*npc))
        {
            Event(
                L"\uc7a5\ud130\uc5d0\uc11c \uac70\ub798\ud560 \uc0ac\ub78c\uc5d0\uac8c \uac00\uae4c\uc774 \uac00\uc790.");
            return;
        }
        trade.partner = npc->Id();
        trade.message =
            L"\ubb3c\uac74\uc744 \uace0\ub978 \ub4a4 \uc218\ub7c9\uacfc \uac00\uaca9\uc744 \ud655\uc778\ud574 \uc8fc\uc138\uc694.";
        Perf::Count(Perf::Counter::ShopOpened);
    }

    void World::EndTrade()
    {
        trade = {};
    }

    std::vector<TradeOffer> World::TradeOffers() const
    {
        Perf::Scope scope(Perf::Cpu::TradeOffers);
        const auto* npc = dynamic_cast<const Npc*>(level.Scene().Find(trade.partner));
        if (!npc || !CanTradeWith(*npc))
        {
            return {};
        }

        const int market = WorldLayout::MarketAt(npc->WorldPosition());
        const auto& goods = VillageMarketGoods[market];
        std::vector<TradeOffer> offers;
        auto add = [&](TradeAction action,
                       const wchar_t* name,
                       std::wstring description,
                       int price,
                       int stock,
                       int maximum,
                       const wchar_t* unavailable,
                       int healing = 0)
        {
            offers.push_back({action,
                              name,
                              std::move(description),
                              maximum > 0 ? L"" : unavailable,
                              price,
                              stock,
                              maximum,
                              healing});
        };
        const auto& stats = level.stats;
        if (IsShopkeeper(*npc))
        {
            add(TradeAction::BuyPotion,
                L"\ud68c\ubcf5\uc57d \uad6c\ub9e4",
                L"\uccb4\ub825\uc744 \ucd5c\ub300 " + std::to_wstring(stats.PotionHealing()) +
                    L" \ud68c\ubcf5\ud55c\ub2e4. \uac00\ubc29\uc774\ub098 Q\ub85c \ub9c8\uc2e4 \uc218 \uc788\ub2e4.",
                goods.potionPrice,
                npc->food,
                TransferLimit(stats.coins, npc->food, goods.potionPrice, stats.potions, npc->coins),
                npc->food <= 0
                    ? L"\ud68c\ubcf5\uc57d\uc774 \ub2e4 \ub5a8\uc5b4\uc84c\ub2e4."
                    : L"\ub3c8\uc774\ub098 \ubcf4\uad00\ud560 \uc5ec\uc720\uac00 \ubd80\uc871\ud558\ub2e4.");
            add(TradeAction::SellHide,
                L"\uac00\uc8fd \ud310\ub9e4",
                L"\uc0ac\ub0e5\uc73c\ub85c \uc5bb\uc740 \uac00\uc8fd\uc744 \uc7a5\ud130\uc5d0\uc11c \ud310\ub2e4.",
                goods.hidePrice,
                stats.hides,
                TransferLimit(npc->coins, stats.hides, goods.hidePrice, npc->hides, stats.coins),
                stats.hides <= 0
                    ? L"\ud314 \uac00\uc8fd\uc774 \uc5c6\ub2e4."
                    : L"\uc0c1\uc778\uc758 \ub3c8\uc774\ub098 \ubcf4\uad00\ud560 \uc5ec\uc720\uac00 \ubd80\uc871\ud558\ub2e4.");
        }
        if (npc->job == Job::Resident)
        {
            int limit = stats.health < stats.MaxHealth()
                            ? TransferLimit(stats.coins, npc->food, goods.mealPrice, 0, npc->coins)
                            : 0;
            add(TradeAction::BuyMeal,
                goods.meal,
                L"\uc5ec\uae30\uc11c \uba39\uace0 \uccb4\ub825\uc744 " + std::to_wstring(goods.mealHealing) +
                    L" \ud68c\ubcf5\ud55c\ub2e4. \uac00\ubc29\uc5d0 \ub2f4\uae30\uc9c0 \uc54a\ub294\ub2e4.",
                goods.mealPrice,
                npc->food,
                (std::min)(1, limit),
                stats.health >= stats.MaxHealth()
                    ? L"\uc9c0\uae08\uc740 \ubab8\uc774 \uba40\uca61\ud558\ub2e4."
                : npc->food <= 0
                    ? L"\ub0a8\uc740 \uc74c\uc2dd\uc774 \uc5c6\ub2e4."
                    : L"\ub3c8\uc774\ub098 \uac70\ub798\ud560 \uc5ec\uc720\uac00 \ubd80\uc871\ud558\ub2e4.",
                goods.mealHealing);
        }
        if (Holder(ledger) == npc->Id() && IsShopkeeper(*npc))
        {
            add(TradeAction::BuyLedger,
                L"\uc7a5\ubd80 \ub418\uc0ac\uae30",
                L"\uc774 \uc0ac\ub78c\uc774 \uac00\uc9c4 \uc7a5\ubd80 \uc6d0\ubcf8\uc744 \uc270 \ub0e5\uc5d0 \ub418\uc0b0\ub2e4.",
                50,
                1,
                (std::min)(1, TransferLimit(stats.coins, 1, 50, 0, npc->coins)),
                L"\uc7a5\ubd80\ub97c \ub418\uc0b4 \ub3c8\uc774\ub098 \uac70\ub798\ud560 \uc5ec\uc720\uac00 \ubd80\uc871\ud558\ub2e4.");
        }
        if (HasLedgerSaleOffer(*npc))
        {
            const bool authority = npc->job == Job::Guard;
            const int price = authority ? 30 : 40;
            const bool ready = copied && ledgerAccountsHeard.all();
            add(TradeAction::SellLedger,
                authority ? L"\uc7a5\ubd80\ub97c \uad00\uccad\uc5d0 \ub9e1\uae30\uae30"
                          : L"\uc7a5\ubd80 \uc6d0\ubcf8 \ud310\ub9e4",
                authority
                    ? L"\uad00\uccad\uc774 \uc6d0\ubcf8\uc744 \ub300\uc870\ud558\uace0 \ud604\uc7a5\uc744 \ud1b5\uc81c\ud55c\ub2e4. \uacf5\uac1c \uc2dc\uc810\uc740 \uad00\uccad\uc774 \uc815\ud55c\ub2e4."
                    : L"\uc6d0\ubcf8\uc740 \ubd80\ub450 \uc0c1\ud68c\ub85c \uac04\ub2e4. \uc0c1\ud68c\uac00 \uc625\ubd84\uc5d0\uac8c \uc61b \uc57d\uac12\uc744 \ubb3c\uc744 \uc218 \uc788\ub2e4.",
                price,
                1,
                ready ? (std::min)(1, TransferLimit(npc->coins, 1, price, 0, stats.coins)) : 0,
                !copied
                    ? L"\uba3c\uc800 \uc7a5\ud130 \uac8c\uc2dc\ud310\uc5d0\uc11c \uc7a5\ubd80 \uc0ac\ubcf8\uc744 \ub0a8\uae30\uc790."
                : !ledgerAccountsHeard.all()
                    ? L"\uae08\ube5b \ud45c\uc2dc\ub97c \ub530\ub77c \uc7a5\ubd80\uc5d0 \uc5bd\ud78c \ub124 \uc0ac\ub78c\uc758 \uc0ac\uc815\uc744 \uba3c\uc800 \ub4e3\uc790."
                    : L"\uc0c1\ub300\uc758 \ub3c8\uc774\ub098 \uac70\ub798\ud560 \uc5ec\uc720\uac00 \ubd80\uc871\ud558\ub2e4.");
        }
        if (HasKeyHandoffOffer(*npc))
        {
            add(TradeAction::GiveKey,
                L"\uc218\ubb38 \uc5f4\uc1e0 \ub9e1\uae30\uae30",
                L"\uc774 \uc0ac\ub78c\uc5d0\uac8c \uc5f4\uc1e0\ub97c \ub118\uae30\uace0 \uc218\ubb38\uc744 \uc5f4\ub3c4\ub85d \ub9e1\uae34\ub2e4.",
                0,
                1,
                1,
                L"");
        }
        Perf::Count(Perf::Counter::ShopOffersListed, offers.size());
        return offers;
    }

    bool World::ExecuteTrade(TradeAction action, int quantity)
    {
        Perf::Scope scope(Perf::Cpu::TradeCommit);
        Perf::Count(Perf::Counter::ShopAttempts);
        auto reject = [&](const std::wstring& message)
        {
            trade.message = message;
            Perf::Count(Perf::Counter::ShopRejected);
            return false;
        };
        auto* npc = dynamic_cast<Npc*>(level.Scene().Find(trade.partner));
        if (!trade.Active() || !npc || !CanTradeWith(*npc))
        {
            return reject(
                L"\uc9c0\uae08\uc740 \uc774 \uc0ac\ub78c\uacfc \uac70\ub798\ud560 \uc218 \uc5c6\ub2e4. \ucc3d\uc744 \ub2eb\uace0 \ub2e4\uc2dc \ub2e4\uac00\uac00 \ubcf4\uc790.");
        }
        const auto offers = TradeOffers();
        auto selected = std::find_if(offers.begin(),
                                     offers.end(),
                                     [&](const TradeOffer& offer)
                                     {
                                         return offer.action == action;
                                     });
        if (selected == offers.end() || quantity <= 0 || quantity > selected->maximum)
        {
            return reject(
                selected != offers.end() && !selected->unavailable.empty()
                    ? selected->unavailable
                    : L"\ub3c8\uacfc \uc7ac\uace0\ub97c \ub2e4\uc2dc \ud655\uc778\ud558\uace0 \uc218\ub7c9\uc744 \uc904\uc5ec \ubcf4\uc790.");
        }
        const int total = selected->price * quantity; // Fresh offer limits bound all integer transfers.
        auto& stats = level.stats;
        switch (action)
        {
        case TradeAction::BuyPotion:
            stats.coins -= total;
            npc->coins += total;
            npc->food -= quantity;
            stats.potions += quantity;
            break;
        case TradeAction::SellHide:
            npc->coins -= total;
            stats.coins += total;
            stats.hides -= quantity;
            npc->hides += quantity;
            break;
        case TradeAction::BuyMeal:
            stats.coins -= total;
            npc->coins += total;
            --npc->food;
            stats.health += (std::min)(selected->healing, stats.MaxHealth() - stats.health);
            break;
        case TradeAction::BuyLedger:
            stats.coins -= total;
            npc->coins += total;
            Transfer(ledger, level.Player().Id());
            break;
        case TradeAction::SellLedger:
            npc->coins -= total;
            stats.coins += total;
            npc->knowledge |= Knowledge::Ledger;
            npc->knownLedgerHolder = npc->Id();
            npc->thinkTime = 0;
            Transfer(ledger, npc->Id());
            ChooseRecord(npc->job == Job::Guard ? RecordChoice::Authority : RecordChoice::Sold);
            UpdateQuest();
            break;
        case TradeAction::GiveKey:
            npc->knowledge |= Knowledge::Key | Knowledge::Plans;
            Transfer(key, npc->Id());
            npc->thinkTime = 0;
            break;
        }
        trade.message =
            selected->name + L" " + std::to_wstring(quantity) + L"\uac1c \uac70\ub798 \uc644\ub8cc";
        if (total > 0)
        {
            trade.message += L" \u00b7 " + std::to_wstring(total) + L"\ub0e5";
        }
        if (action == TradeAction::GiveKey)
        {
            trade.message =
                L"\uc5f4\uc1e0\ub97c \ub9e1\uacbc\ub2e4. \uc218\ubb38\uc744 \uc5f4\ub7ec \uac00\ub294\uc9c0 \ud655\uc778\ud574 \ubcf4\uc790.";
        }
        if (action != TradeAction::SellLedger)
        {
            Event(trade.message);
        }
        Perf::Count(Perf::Counter::NpcTrades);
        Perf::Count(Perf::Counter::ShopUnits, quantity);
        return true;
    }
} // namespace Harbor

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"
using namespace RE;

namespace NoFollowerPushAfterDoors {
    NiPoint3 g_playerPosition = NiPoint3(0.0f, 0.0f, 0.0f);
    TESObjectCELL* g_playerCell = nullptr;
    TESWorldSpace* g_playerWorldSpace = nullptr;
    const float g_minDistance = 20.0f;
    const float g_maxDistance = 10000.0f;

    struct CellLoadedSink : public BSTEventSink<TESCellFullyLoadedEvent> {
        BSEventNotifyControl ProcessEvent(
            const TESCellFullyLoadedEvent* a_event,
            BSTEventSource<TESCellFullyLoadedEvent>*
        ) override {
            if (g_playerCell || g_playerWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            const auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            g_playerPosition = playerRef->GetPosition();
            g_playerCell = playerRef->GetParentCell();
            g_playerWorldSpace = playerRef->GetWorldspace();
            //ConsoleLog::GetSingleton()->Print("Player position saved: (%f, %f, %f)", g_playerPosition.x, g_playerPosition.y, g_playerPosition.z);
            return BSEventNotifyControl::kContinue;
        }
    };
    static CellLoadedSink g_cellLoadedSink;

    struct MenuOpenCloseSink : public BSTEventSink<MenuOpenCloseEvent> {
        BSEventNotifyControl ProcessEvent(
            const MenuOpenCloseEvent* a_event,
            BSTEventSource<MenuOpenCloseEvent>*
        ) override {
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->menuName != "Loading Menu") {
                return BSEventNotifyControl::kContinue;
            }
            const auto holder = ScriptEventSourceHolder::GetSingleton();
            if (!holder) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->opening) {
                g_playerCell = nullptr;
                g_playerWorldSpace = nullptr;
                holder->AddEventSink(&g_cellLoadedSink);
                return BSEventNotifyControl::kContinue;
            }
            holder->RemoveEventSink(&g_cellLoadedSink);
            if (!g_playerCell && !g_playerWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            const auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            const auto inSameCell = g_playerCell && playerRef->GetParentCell() == g_playerCell;
            const auto inSameWorldSpace = g_playerWorldSpace && playerRef->GetWorldspace() == g_playerWorldSpace;
            if (!inSameCell && !inSameWorldSpace) {
                //ConsoleLog::GetSingleton()->Print("Player is not in the same cell or worldspace.");
                return BSEventNotifyControl::kContinue;
            }
            const auto distance = playerRef->GetPosition().GetDistance(g_playerPosition);
            if (distance <= g_minDistance || distance >= g_maxDistance) {
                //ConsoleLog::GetSingleton()->Print("Player is outside the allowed distance range");
                return BSEventNotifyControl::kContinue;
            }
            playerRef->SetPosition(g_playerPosition, true);
            //ConsoleLog::GetSingleton()->Print("Player position restored: (%f, %f, %f)", g_playerPosition.x, g_playerPosition.y, g_playerPosition.z);
            g_playerCell = nullptr;
            g_playerWorldSpace = nullptr;
            return BSEventNotifyControl::kContinue;
        }
    };
    static MenuOpenCloseSink g_menuOpenCloseSink;

    SKSEPluginLoad(const SKSE::LoadInterface* skse) {
        SKSE::Init(skse);
        SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
            if (message->type == SKSE::MessagingInterface::kDataLoaded) {
                if (const auto holder = UI::GetSingleton()) {
                    holder->AddEventSink(&g_menuOpenCloseSink);
                }
            }
            if (message->type == SKSE::MessagingInterface::kPostLoadGame) {
                g_playerCell = nullptr;
                g_playerWorldSpace = nullptr;
            }
        });

        return true;
    }
}
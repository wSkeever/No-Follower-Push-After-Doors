#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"
using namespace RE;

namespace NoFollowerPushAfterDoors {
    NiPoint3 g_playerPosition = NiPoint3(0.0f, 0.0f, 0.0f);
    TESObjectCELL* g_playerCell = nullptr;
    TESWorldSpace* g_playerWorldSpace = nullptr;
    float g_minDistance = 20.0f;
    float g_maxDistance = 10000.0f;
    bool g_menuOpen = false;

    struct CellLoadedSink : public BSTEventSink<TESCellFullyLoadedEvent> {
        BSEventNotifyControl ProcessEvent(
            const TESCellFullyLoadedEvent* a_event,
            BSTEventSource<TESCellFullyLoadedEvent>*
        ) override {
            if (!g_menuOpen) {
                //ConsoleLog::GetSingleton()->Print("Menu is not open, skipping player position save.");
                return BSEventNotifyControl::kContinue;
            }
            if (g_playerCell || g_playerWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            auto playerRef = PlayerCharacter::GetSingleton();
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
            if (a_event->opening) {
                g_menuOpen = true;
                g_playerCell = nullptr;
                g_playerWorldSpace = nullptr;
                return BSEventNotifyControl::kContinue;
            }
            if (!g_playerCell && !g_playerWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            g_menuOpen = false;
            auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            auto inSameCell = g_playerCell && playerRef->GetParentCell() == g_playerCell;
            auto inSameWorldSpace = g_playerWorldSpace && playerRef->GetWorldspace() == g_playerWorldSpace;
            if (!inSameCell && !inSameWorldSpace) {
                //ConsoleLog::GetSingleton()->Print("Player is not in the same cell or worldspace.");
                return BSEventNotifyControl::kContinue;
            }
            auto distance = playerRef->GetPosition().GetDistance(g_playerPosition);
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

    static CellLoadedSink g_cellLoadedSink;
    static MenuOpenCloseSink g_menuOpenCloseSink;

    SKSEPluginLoad(const SKSE::LoadInterface* skse) {
        SKSE::Init(skse);
        SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
            if (message->type == SKSE::MessagingInterface::kDataLoaded) {
                if (auto holder = ScriptEventSourceHolder::GetSingleton()) {
                    holder->AddEventSink(&g_cellLoadedSink);
                }
                if (auto holder = UI::GetSingleton()) {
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
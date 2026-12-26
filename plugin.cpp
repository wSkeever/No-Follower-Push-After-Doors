#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"
using namespace RE;

namespace NoFollowerPushAfterDoors {
    NiPoint3 g_playerPosition = NiPoint3(0.0f, 0.0f, 0.0f);
    TESObjectCELL* g_playerCell = nullptr;
    TESWorldSpace* g_playerWorldSpace = nullptr;
    bool g_menuOpen = false;
    const float g_minDistance = 20.0f;
    const float g_maxDistance = 10000.0f;

    struct CellAttachDetachEventSink : public BSTEventSink<TESCellAttachDetachEvent> {
        BSEventNotifyControl ProcessEvent(const TESCellAttachDetachEvent* a_event,
                                          BSTEventSource<TESCellAttachDetachEvent>*
        ) override {
            if (g_playerCell || g_playerWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            if (!g_menuOpen) {
                return BSEventNotifyControl::kContinue;
            }
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            if (!a_event->attached) {
                return BSEventNotifyControl::kContinue;
            }
            const auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            g_playerPosition = playerRef->GetPosition();
            g_playerCell = playerRef->GetParentCell();
            g_playerWorldSpace = playerRef->GetWorldspace();
            ConsoleLog::GetSingleton()->Print("Player position saved: (%f, %f, %f)", g_playerPosition.x,
                                              g_playerPosition.y, g_playerPosition.z);
            return BSEventNotifyControl::kContinue;
        }
    };
    static CellAttachDetachEventSink g_cellAttachDetachEventSink;

    void HandleMenuClose() {
        g_menuOpen = false;
        if (!g_playerCell && !g_playerWorldSpace) {
            return;
        }
        const auto playerRef = PlayerCharacter::GetSingleton();
        if (!playerRef) {
            return;
        }
        const auto inSameCell = g_playerCell && playerRef->GetParentCell() == g_playerCell;
        const auto inSameWorldSpace = g_playerWorldSpace && playerRef->GetWorldspace() == g_playerWorldSpace;
        if (!inSameCell && !inSameWorldSpace) {
            return;
        }
        const auto distance = playerRef->GetPosition().GetDistance(g_playerPosition);
        if (distance <= g_minDistance || distance >= g_maxDistance) {
            return;
        }
        playerRef->SetPosition(g_playerPosition, true);
        g_playerCell = nullptr;
        g_playerWorldSpace = nullptr;
        return;
    }

    void HandleMenuOpen() {
        if (g_menuOpen) {
            return;
        }
        g_menuOpen = true;
        g_playerCell = nullptr;
        g_playerWorldSpace = nullptr;
    }

    struct MenuOpenCloseSink : public BSTEventSink<MenuOpenCloseEvent> {
        BSEventNotifyControl ProcessEvent(
            const MenuOpenCloseEvent* a_event,
            BSTEventSource<MenuOpenCloseEvent>*
        ) override {
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->opening && (a_event->menuName == "Fader Menu" || a_event->menuName == "Loading Menu")) {
                HandleMenuOpen();
            } else if (!a_event->opening && a_event->menuName == "Loading Menu") {
                HandleMenuClose();
            }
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
                if (const auto holder = ScriptEventSourceHolder::GetSingleton()) {
                    holder->AddEventSink(&g_cellAttachDetachEventSink);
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
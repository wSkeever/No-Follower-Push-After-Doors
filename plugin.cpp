#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"
using namespace RE;

namespace NoFollowerPushAfterDoors {
    float g_activationTime = FLT_MIN;
    NiPoint3 g_destinationPosition = NiPoint3(0.0f, 0.0f, 0.0f);
    TESObjectCELL* g_destinationCell = nullptr;
    TESWorldSpace* g_destinationWorldSpace = nullptr;
    const float g_minDistance = 20.0f;
    const float g_maxDistance = 10000.0f;
    const float g_maxTimeElapsed = 5.0f;

    struct MenuOpenCloseSink : public BSTEventSink<MenuOpenCloseEvent> {
        BSEventNotifyControl ProcessEvent(
            const MenuOpenCloseEvent* a_event,
            BSTEventSource<MenuOpenCloseEvent>*
        ) override {
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->opening) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->menuName != "Loading Menu") {
                return BSEventNotifyControl::kContinue;
            }
            auto calendar = Calendar::GetSingleton();
            if (calendar) {
                const auto currentTime = calendar->GetCurrentGameTime();
                const auto timescale = calendar->GetTimescale();
                const auto timeElapsed = (currentTime - g_activationTime) * 86400.0f / timescale;
                //ConsoleLog::GetSingleton()->Print("Time elapsed since activation: %f seconds", timeElapsed);
                if (timeElapsed > g_maxTimeElapsed) {
                    return BSEventNotifyControl::kContinue;
                }
            }
            if (!g_destinationCell && !g_destinationWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            const auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            const auto inSameCell = g_destinationCell && playerRef->GetParentCell() == g_destinationCell;
            const auto inSameWorldSpace = g_destinationWorldSpace && playerRef->GetWorldspace() == g_destinationWorldSpace;
            if (!inSameCell && !inSameWorldSpace) {
                return BSEventNotifyControl::kContinue;
            }
            const auto distance = playerRef->GetPosition().GetDistance(g_destinationPosition);
            if (distance <= g_minDistance || distance >= g_maxDistance) {
                return BSEventNotifyControl::kContinue;
            }
            playerRef->SetPosition(g_destinationPosition, true);
            g_destinationCell = nullptr;
            g_destinationWorldSpace = nullptr;
            g_activationTime = FLT_MIN;
            return BSEventNotifyControl::kContinue;
        }
    };
    static MenuOpenCloseSink g_menuOpenCloseSink;

    struct ActivateSink : public BSTEventSink<TESActivateEvent> {
        BSEventNotifyControl ProcessEvent(const TESActivateEvent* a_event,
                                          BSTEventSource<TESActivateEvent>*) override {
            if (!a_event) {
                return BSEventNotifyControl::kContinue;
            }
            const auto playerRef = PlayerCharacter::GetSingleton();
            if (!playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->actionRef.get() != playerRef) {
                return BSEventNotifyControl::kContinue;
            }
            const auto targetRef = a_event->objectActivated.get();
            if (!targetRef) {
                return BSEventNotifyControl::kContinue;
            }
            const auto teleportExtra = targetRef->extraList.GetByType<RE::ExtraTeleport>();
            if (!teleportExtra) {
                return BSEventNotifyControl::kContinue;
            }
            const auto teleportData = teleportExtra->teleportData;
            if (!teleportData) {
                return BSEventNotifyControl::kContinue;
            }
            const auto teleportDoor = teleportData->linkedDoor.get();
            if (!teleportDoor) {
                return BSEventNotifyControl::kContinue;
            }
            g_destinationPosition = teleportData->position;
            g_destinationCell = teleportDoor->GetParentCell();
            g_destinationWorldSpace = teleportDoor->GetWorldspace();
            auto calendar = Calendar::GetSingleton();
            if (calendar) {
                g_activationTime = calendar->GetCurrentGameTime();
            }
            //ConsoleLog::GetSingleton()->Print("Player position saved: (%f, %f, %f)", g_destinationPosition.x, g_destinationPosition.y, g_destinationPosition.z);
            return BSEventNotifyControl::kContinue;
        }
    };
    static ActivateSink g_activateSink;

    SKSEPluginLoad(const SKSE::LoadInterface* skse) {
        SKSE::Init(skse);
        SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
            if (message->type == SKSE::MessagingInterface::kDataLoaded) {
                if (const auto holder = UI::GetSingleton()) {
                    holder->AddEventSink(&g_menuOpenCloseSink);
                }
                if (const auto holder = ScriptEventSourceHolder::GetSingleton()) {
                    holder->AddEventSink(&g_activateSink);
                }
            }
            if (message->type == SKSE::MessagingInterface::kPostLoadGame) {
                g_destinationCell = nullptr;
                g_destinationWorldSpace = nullptr;
                g_activationTime = FLT_MIN;
            }
        });

        return true;
    }
}
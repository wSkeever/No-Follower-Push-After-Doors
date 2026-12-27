#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"
using namespace RE;

namespace NoFollowerPushAfterDoors {
    float g_activationTime = FLT_MIN;
    int g_menuCloseCount = 0;
    bool g_isAutoLoadDoor = false;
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
            if (a_event->menuName != "Loading Menu") {
                return BSEventNotifyControl::kContinue;
            }
            if (a_event->opening) {
                return BSEventNotifyControl::kContinue;
            }
            auto calendar = Calendar::GetSingleton();
            if (calendar) {
                const auto currentTime = calendar->GetCurrentGameTime();
                const auto timescale = calendar->GetTimescale();
                const auto timeElapsed = (currentTime - g_activationTime) * 86400.0f / timescale;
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
                g_destinationCell = nullptr;
                g_destinationWorldSpace = nullptr;
                g_activationTime = FLT_MIN;
                return BSEventNotifyControl::kContinue;
            }
            const auto playerPosition = playerRef->GetPosition();
            const auto distance = playerPosition.GetDistance(g_destinationPosition);
            if (distance <= g_minDistance || distance >= g_maxDistance) {
                g_destinationCell = nullptr;
                g_destinationWorldSpace = nullptr;
                g_activationTime = FLT_MIN;
                return BSEventNotifyControl::kContinue;
            }
            playerRef->SetPosition(g_destinationPosition, true);
            // auto load doors has 2 menu close events for some reason, so we do it for both.
            if (g_menuCloseCount > 0 || !g_isAutoLoadDoor) {
                g_destinationCell = nullptr;
                g_destinationWorldSpace = nullptr;
                g_activationTime = FLT_MIN;
                g_isAutoLoadDoor = false;
            }
            g_menuCloseCount += 1;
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
            const auto doorForm = targetRef->GetBaseObject()->As<TESObjectDOOR>();
            g_isAutoLoadDoor = doorForm && doorForm->flags.all(TESObjectDOOR::Flag::kAutomatic);
            auto calendar = Calendar::GetSingleton();
            if (calendar) {
                g_activationTime = calendar->GetCurrentGameTime();
            }
            g_menuCloseCount = 0;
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
                g_menuCloseCount = 0;
                g_isAutoLoadDoor = false;
            }
        });

        return true;
    }
}
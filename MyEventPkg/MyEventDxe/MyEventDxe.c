#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Guid/EventGroup.h>
#include <Library/UefiBootServicesTableLib.h>

typedef struct _MY_EVENT_CONTEXT {
    UINTN       TickCount;
    EFI_EVENT   Event;
} MY_EVENT_CONTEXT;

STATIC MY_EVENT_CONTEXT mMyEventCtx = {0, NULL};

VOID
EFIAPI
OnCustomEvent(
    IN EFI_EVENT    Event,
    IN VOID         *Context
    )
{
    MY_EVENT_CONTEXT* Ctx = (MY_EVENT_CONTEXT*)Context;

    DEBUG ((DEBUG_INFO, "[MyEventDxe] Test OnCustomEvent Called\n"));
    Ctx->TickCount++;

    DEBUG ((DEBUG_INFO, "[MyEventDxe] Check the TickCount Value of the Event Context: 0x%08X\n", Ctx->TickCount));

    if (Ctx->TickCount > 10) {
        gBS->SetTimer(Event, TimerCancel, 0);
    }
}

EFI_STATUS
EFIAPI
MyEventDxeEntryPoint(
    IN EFI_HANDLE       ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
    )
{
    EFI_STATUS  Status;
    EFI_EVENT   CustomEvent;

    DEBUG ((DEBUG_INFO, "[MyEventDxe]: This is MyEventDxe Module\n"));

    Status = gBS->CreateEvent(
        // EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnCustomEvent, &mMyEventCtx, &CustomEvent
        EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnCustomEvent, &mMyEventCtx, &CustomEvent
    );
    if (EFI_ERROR(Status)) {
        DEBUG( (DEBUG_ERROR, "[MyEventDxe] Failed to create Event\n"));
    }

    for (UINTN it = 0; it < 30; it++) {
        DEBUG( (DEBUG_INFO, ">>>>>>>>>> [MyEventDxe] SIGNAL EVENT >>>>>>>>>>>>>\n"));
        // gBS->SignalEvent(CustomEvent);
        gBS->SetTimer(CustomEvent, TimerPeriodic, 10000000);
        DEBUG( (DEBUG_INFO, ">>>>>>>>>> [MyEventDxe] SIGNAL EVENT >>>>>>>>>>>>>\n"));
    }

    return EFI_SUCCESS;
}

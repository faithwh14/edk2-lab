#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Guid/EventGroup.h>
#include <Library/UefiBootServicesTableLib.h>

typedef struct _MY_EVENT_CONTEXT {
    UINTN       TickCount;
    EFI_EVENT   Event;
} MY_EVENT_CONTEXT;

STATIC MY_EVENT_CONTEXT mMyEventCtx;

VOID
EFIAPI
OnCustomEvent(
    IN EFI_EVENT    Event,
    IN VOID         *Context
    )
{
       DEBUG ((DEBUG_INFO, "[MyEventDxe] Test OnCustomEvent Called\n"));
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
        EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnCustomEvent, &mMyEventCtx, &CustomEvent
    );
    if (EFI_ERROR(Status)) {
        DEBUG( (DEBUG_ERROR, "[MyEventDxe] Failed to create Event\n"));
    }

    DEBUG( (DEBUG_INFO, ">>>>>>>>>> [MyEventDxe] SIGNAL EVENT >>>>>>>>>>>>>\n"));
    gBS->SignalEvent(CustomEvent);
    DEBUG( (DEBUG_INFO, ">>>>>>>>>> [MyEventDxe] SIGNAL EVENT >>>>>>>>>>>>>\n"));

    return EFI_SUCCESS;
}

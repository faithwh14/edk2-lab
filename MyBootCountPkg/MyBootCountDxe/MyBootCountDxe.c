#include <Uefi.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/DebugLib.h>

#include "MyBootCountDxe.h"


MyCountData mMyCountData;

EFI_STATUS
GetMyBootCount(VOID)
{
    EFI_STATUS  Status;
    UINTN       Size;

    Size = sizeof(MyCountData);

    Status = gRT->GetVariable(
        MY_BOOT_COUNT_VAR_NAME,
        &gMyBootCountVarGuid,
        NULL,
        &Size,
        &mMyCountData
    );
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "[MyBootCount] Failed to get BootCount variable %r\n", Status));
    } else {
        DEBUG((DEBUG_INFO, "[MyBootCount] Successfully get BootCount Variable Count"
            ": %d and Enable:%s\n", mMyCountData.Count, mMyCountData.Enable ? "True" : "False"));
    }

    return Status;
}

EFI_STATUS
SetMyBootCount(VOID)
{
    EFI_STATUS  Status;
    UINTN       Size;

    Size = sizeof(MyCountData);

    mMyCountData.Count = 32;
    mMyCountData.Enable = TRUE;

    Status = gRT->SetVariable(
        MY_BOOT_COUNT_VAR_NAME,
        &gMyBootCountVarGuid,
        
        EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
        Size,
        &mMyCountData
    );
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "[MyBootCount] Failed to set BootCount variable %r\n", Status));
    } else {
        DEBUG((DEBUG_INFO, "[MyBootCount] Successfully set BootCount Variable Count"
            ": %d and Enable:%s\n", mMyCountData.Count, mMyCountData.Enable ? "True" : "False"));
    }

    return Status;
}

EFI_STATUS
EFIAPI
MyBootCountDxeEntry(
    IN EFI_HANDLE           ImageHandle,
    IN EFI_SYSTEM_TABLE*    SystemTable
    )
{

    DEBUG((DEBUG_INFO, "[MyBootCountDxe] Test This MyBootCountDxeEntry\n"));

    // Ignore the Status, lazy to handle
    GetMyBootCount();

    SetMyBootCount();

    GetMyBootCount();

    return EFI_SUCCESS;
}

#include <Uefi.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/DebugLib.h>

EFI_STATUS
EFIAPI
MyBootCountDxeEntry(
    IN EFI_HANDLE           ImageHandle,
    IN EFI_SYSTEM_TABLE*    SystemTable
    )
{
    DEBUG((DEBUG_INFO, "[MyBootCountDxe] Test This MyBootCountDxeEntry\n"));

    return EFI_SUCCESS;
}

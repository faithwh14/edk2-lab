#include <Uefi.h>
#include <Library/PeimEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>


EFI_STATUS
EFIAPI
MyUbaPpiEntry(
    IN          EFI_PEI_FILE_HANDLE FileHandle,
    IN CONST    EFI_PEI_SERVICES    **PeiServices
    )
{
    DEBUG ((DEBUG_INFO, "[MyUbaPpi] Test first time on the pei phase module\n"));

    return EFI_SUCCESS;
}

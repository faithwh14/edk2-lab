#include <Uefi.h>
#include <Library/PeimEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>


EFI_STATUS
EFIAPI
OnMemoryReady(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *Ppi
    )
{
    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] Memory Initialization finished\n"));

    return EFI_SUCCESS;
}

EFI_PEI_NOTIFY_DESCRIPTOR mNotify = {
    EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
    &gEfiPeiMemoryDiscoveredPpiGuid,
    OnMemoryReady
};


EFI_STATUS
EFIAPI
MyUbaPpiEntry(
    IN          EFI_PEI_FILE_HANDLE FileHandle,
    IN CONST    EFI_PEI_SERVICES    **PeiServices
    )
{
    EFI_STATUS Status;

    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] Test first time on the pei phase module\n"));

    Status = PeiServicesNotifyPpi(&mNotify);
    if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_ERROR, "[MyUbaPpiPkg] Failed to set notify service to ram ready\n"));
    }

    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] OnMemoryReady Registered\n"));   

    return EFI_SUCCESS;
}

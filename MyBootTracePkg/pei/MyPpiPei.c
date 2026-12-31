#include <Uefi.h>
#include <Library/PeimEntryPoint.h>

EFI_STATUS
EFIAPI
MyPpiPei(
  IN PEI_FILE_HANDLE      FileHandle,
  CONST EFI_PEI_SERVICES  **PeiServices
  )
{
  EFI_STATUS Status;

  return EFI_SUCCESS;
}

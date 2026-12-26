#include <PiSmm.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/SmmServicesTableLib.h>

#define SMI_CMD_PORT  0xB2
#define MY_SMI_CMD    0x55

STATIC EFI_STATUS
EFIAPI
MySmiHandler (
  IN     EFI_HANDLE  DispatchHandle,
  IN     CONST VOID  *Context        OPTIONAL,
  IN OUT VOID        *CommBuffer     OPTIONAL,
  IN OUT UINTN       *CommBufferSize OPTIONAL
  )
{
  if (IoRead8 (SMI_CMD_PORT) != MY_SMI_CMD) {
    return EFI_WARN_INTERRUPT_SOURCE_PENDING;    // not mine
  }

  DEBUG ((DEBUG_INFO, "[MySmm] SMI 0x%x handled\n", MY_SMI_CMD));
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MySmmEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  DispatchHandle = NULL;

  DEBUG ((DEBUG_INFO, "[MySmm] Entry\n"));
  Status = gSmst->SmiHandlerRegister (MySmiHandler, NULL, &DispatchHandle);
  DEBUG ((DEBUG_INFO, "[MySmm] Register: %r\n", Status));
  return Status;
}

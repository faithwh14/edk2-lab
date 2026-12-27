/** @file
  MySmmDxe - registers one root SMI handler and answers software SMI 0x55.
**/

// 1. INCLUDES
//    - the base header for SMM drivers (not PiDxe.h)
//    - one library for each: gSmst, DEBUG, reading an I/O port
// #include <Uefi.h>
#include <PiSmm.h>
#include <Library/SmmServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
// #include <Library/UefiDriverEntryPoint.h>

// 2. MACROS
//    - the software SMI port number
//    - my SMI value
#define SW_SMI_PORT   0xB2
#define SW_SMI_VALUE  0x55


// 3. GLOBALS
//    - something to keep the DispatchHandle in
//    - bonus: a counter, how many times my SMI came
STATIC EFI_HANDLE mDispatchHandle;
STATIC UINTN      mCounter = 0;

// 4. HANDLER        look up: uf EFI_SMM_HANDLER_ENTRY_POINT2
//    4a. read the SMI value from the port      look up: uf IoRead8
//    4b. not my value?  -> return "not mine", others still get asked
//    4c. my value?      -> print one [MySmm] line
//    4d. return "mine, done"
EFI_STATUS
EFIAPI
MySmiHandler(
  IN EFI_HANDLE   DispatchHandle,
  IN CONST VOID   *Context OPTIONAL,
  IN OUT VOID     *ComBuffer OPTIONAL,
  IN OUT UINTN    *ComBufferSize OPTIONAL
  )
{
  UINT8       PortValue;

  PortValue = IoRead8(SW_SMI_PORT);
  if (PortValue != SW_SMI_VALUE) {
    return EFI_WARN_INTERRUPT_SOURCE_PENDING;
  }

  mCounter++;
  DEBUG ((DEBUG_INFO, "[MySmm] Counter %d\n", mCounter));

  return EFI_SUCCESS;
}

// 5. ENTRY POINT    (ImageHandle, SystemTable)
//    5a. print [MySmm] Entry
//    5b. register my handler as a ROOT handler      look up: uf SmiHandlerRegister
//    5c. print the Status with %r
//    5d. return Status

EFI_STATUS
EFIAPI
MySmmDxeEntryPoint(
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  EFI_STATUS Status;

  Status = gSmst->SmiHandlerRegister(
    MySmiHandler, NULL, &mDispatchHandle
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "Something is wrong\n"));
  }

  return EFI_SUCCESS;
}

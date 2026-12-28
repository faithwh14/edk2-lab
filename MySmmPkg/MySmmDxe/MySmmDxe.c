#include <PiSmm.h>
#include <Library/SmmServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>

#include <Guid/MySmmComm.h>
#include <Library/BaseMemoryLib.h>
#include <Library/SmmMemLib.h>

#define SW_SMI_PORT   0xB2
#define SW_SMI_VALUE  0x55

STATIC EFI_HANDLE mDispatchHandle;
STATIC EFI_HANDLE mCommDispatchHandle;

STATIC UINTN      mCounter = 0;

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

EFI_STATUS
EFIAPI
MyCommSmiHandler(
  IN EFI_HANDLE     DispatchHandle,
  IN CONST VOID     *Context OPTIONAL,
  IN OUT VOID       *ComBuffer OPTIONAL,
  IN OUT UINTN      *ComBufferSize  OPTIONAL
  )
{
  MY_SMM_COMM_DATA  Local;

  if ((ComBuffer == NULL) || (ComBufferSize == NULL)) {
    return EFI_SUCCESS;
  }

  if (*ComBufferSize != sizeof (Local)) {
    DEBUG ((DEBUG_ERROR, "Bad Size\n"));
    return EFI_SUCCESS;
  }

  if (!SmmIsBufferOutsideSmmValid ((UINTN)ComBuffer, sizeof (Local))) {
    DEBUG ((DEBUG_ERROR, "Bad Buffer Address\n"));
    return EFI_SUCCESS;
  }

  CopyMem (&Local, ComBuffer, sizeof (Local));
  Local.Sum = Local.FirstNumber + Local.SecondNumber;
  Local.Result = 1;

  // FUNC 6: gSmst->CurrentlyExecutingCpu and gSmst->NumberOfCpus (fields, not functions)
  //   Use:  know which CPU runs this handler, and how many CPUs there are
  //   Do:   print both

  // FUNC 7: SmmCpu->ReadSaveState          include <Protocol/SmmCpu.h>
  //   Use:  read a register as it was just before the SMI
  //   Do:   SmmLocateProtocol with gEfiSmmCpuProtocolGuid (add it to [Protocols] in the .inf),
  //         read EFI_SMM_SAVE_STATE_REGISTER_RAX of the current CPU into a UINT64, print it

  CopyMem (ComBuffer, &Local, sizeof (Local));
  DEBUG ((DEBUG_INFO, "[MySmm] %u + %u = %u\n", Local.FirstNumber, Local.SecondNumber, Local.Sum));

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MyReadyToLockNotify (
  IN CONST EFI_GUID  *Protocol,
  IN VOID            *Interface,
  IN EFI_HANDLE      Handle
  )
{
  DEBUG ((DEBUG_INFO, "[MySmmDxe] SMRAM is locking\n"));

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MySmmDxeEntryPoint (
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  EFI_STATUS  Status;
  UINTN       Size;
  VOID        *Buffer;
  UINTN       Pages;
  VOID        *Registration;

  EFI_PHYSICAL_ADDRESS PhyAddr;

  Status = gSmst->SmiHandlerRegister(
    MySmiHandler, NULL, &mDispatchHandle
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "Failed to register smi handler\n"));
  }

  Status = gSmst->SmiHandlerRegister(
    MyCommSmiHandler, &gMySmmCommGuid, &mCommDispatchHandle
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "Failed to register comm smi handler\n"));
  }

  // Look up arguments with uf, but write Mm instead of Smm:  uf MmAllocatePool

  // FUNC 1: gSmst->SmmAllocatePool, gSmst->SmmFreePool
  //   Use:  small memory inside SMRAM, hidden from the OS
  //   Do:   allocate 64 bytes (type EfiRuntimeServicesData), print the address with %p, free it
  Size = 64;
  Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, Size, (VOID**)&Buffer);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmDxe] AllocatePool failed %r\n", Status));
    // return Status;
  } else {
    // print ("Buffer with %p", Buffer);
    DEBUG ((DEBUG_INFO, "[MySmmDxe] Buffer=%p\n", Buffer));
    gSmst->SmmFreePool(Buffer);
  }

  // FUNC 2: gSmst->SmmAllocatePages, gSmst->SmmFreePages
  //   Use:  the same, but in 4 KB pages
  //   Do:   allocate 1 page (AllocateAnyPages), print the address with %lx, free it
  Pages = 1;
  Status = gSmst->SmmAllocatePages(AllocateAnyPages, EfiRuntimeServicesData, Pages, &PhyAddr);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmDxe] failed to allocate pages %r\n", Status));
  } else {
    DEBUG ((DEBUG_INFO, "[MySmmDxe] pages = %lx\n", PhyAddr));
    gSmst->SmmFreePages(PhyAddr, Pages);
  }

  // FUNC 5: gSmst->SmmRegisterProtocolNotify
  //   Use:  get called when a protocol is installed
  //   Do:   register a callback for gEfiSmmReadyToLockProtocolGuid (add it to [Protocols] in the .inf).
  //         Write the callback above this function, shape: uf EFI_MM_NOTIFY_FN (drop the Mm: EFI_SMM_NOTIFY_FN)
  //         Print "[MySmm] SMRAM is locking" in it
  Status = gSmst->SmmRegisterProtocolNotify(
    &gEfiSmmReadyToLockProtocolGuid, MyReadyToLockNotify, &Registration
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmDxe] Failed to register protocol notify smm %r\n", Status));
    // return Status;
  }

  return EFI_SUCCESS;
}

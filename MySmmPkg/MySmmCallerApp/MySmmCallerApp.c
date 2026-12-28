#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/BaseMemoryLib.h>
#include <Protocol/SmmCommunication.h>
#include <Library/DebugLib.h>

#include "Guid/MySmmComm.h"

EFI_STATUS
EFIAPI
MySmmCallerAppEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS                      Status;
  EFI_SMM_COMMUNICATION_PROTOCOL  *SmmComm;
  EFI_SMM_COMMUNICATE_HEADER    *Header;
  MY_SMM_COMM_DATA                *Data;
  UINTN                           CommSize;

  Status = gBS->LocateProtocol(
    &gEfiSmmCommunicationProtocolGuid, NULL, (VOID**)&SmmComm
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmCallApp] LocateProtocol: %r\n", Status));
    return Status;
  }

  CommSize = OFFSET_OF (EFI_SMM_COMMUNICATE_HEADER, Data) + sizeof(MY_SMM_COMM_DATA);

  Status = gBS->AllocatePool(EfiRuntimeServicesData, CommSize, (VOID**)&Header);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmCallApp] AllocatePool:%r\n", Status));
    return Status;
  }

  CopyGuid (&Header->HeaderGuid, &gMySmmCommGuid);
  Header->MessageLength = sizeof(MY_SMM_COMM_DATA);

  Data = (MY_SMM_COMM_DATA*)Header->Data;

  Data->FirstNumber = 2;
  Data->SecondNumber = 1;
  Data->Sum = 0;
  Data->Result = 0;

  Status = SmmComm->Communicate(SmmComm, Header, &CommSize);
  if (EFI_ERROR(Status)) {
    Print (L"Communicate: %r\n", Status);
    gBS->FreePool (Header);
    return Status;
  }

  Print (L"Status: %r, Sum = %u, Result = %u\n", Status, Data->Sum, Data->Result);

  gBS->FreePool (Header);

  return Status;
}

/** @file
  MySmmCallerApp - sends two numbers to SMM and prints the sum.
**/

// 1. INCLUDES
//    - Uefi.h
//    - Library: UefiBootServicesTableLib, UefiLib, BaseMemoryLib
//    - Protocol/SmmCommunication.h
//    - Guid/MySmmComm.h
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

// 2. ENTRY POINT: MySmmCallerAppEntryPoint (ImageHandle, SystemTable)
//    variables: Status, SmmComm, Header, Data, CommSize
  EFI_STATUS                      Status;
  EFI_SMM_COMMUNICATION_PROTOCOL  *SmmComm;
  EFI_SMM_COMMUNICATE_HEADER    *Header;
  MY_SMM_COMM_DATA                *Data;
  UINTN                           CommSize;

//    2a. locate the communication protocol, check Status
  Status = gBS->LocateProtocol(
    &gEfiSmmCommunicationProtocolGuid, NULL, (VOID**)&SmmComm
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmCallApp] LocateProtocol: %r\n", Status));
    return Status;
  }

//    2b. CommSize = OFFSET_OF (EFI_SMM_COMMUNICATE_HEADER, Data) + my struct
  CommSize = OFFSET_OF (EFI_SMM_COMMUNICATE_HEADER, Data) + sizeof(MY_SMM_COMM_DATA);

//    2c. allocate Header, type EfiRuntimeServicesData, check Status
  Status = gBS->AllocatePool(EfiRuntimeServicesData, CommSize, (VOID**)&Header);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmmCallApp] locate:%r\n", Status));
    return Status;
  }

//    2d. header: copy my GUID into HeaderGuid, set MessageLength
  CopyGuid (&Header->HeaderGuid, &gMySmmCommGuid);
  Header->MessageLength = sizeof(MY_SMM_COMM_DATA);

//    2e. Data = pointer to Header->Data
//        FirstNumber, SecondNumber = my numbers.  Sum, Result = 0
  Data = (MY_SMM_COMM_DATA*)Header->Data;

  Data->FirstNumber = 2;
  Data->SecondNumber = 1;
  Data->Sum = 0;
  Data->Result = 0;

//    2f. Communicate, keep the Status
  Status = SmmComm->Communicate(SmmComm, Header, &CommSize);
  if (EFI_ERROR(Status)) {
    Print (L"Communicate: %r\n", Status);
    gBS->FreePool (Header);
    return Status;
  }

  Print (L"Status: %r, Sum = %u, Result = %u\n", Status, Data->Sum, Data->Result);

//    2g. print Status, Sum and Result.  Free the buffer.  Return Status
  gBS->FreePool (Header);

  return Status;
}

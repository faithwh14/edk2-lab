#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>
#include <Protocol/Smbios.h>
#include <IndustryStandard/SmBios.h>
#include <Library/BaseLib.h>

#define MY_OEM_STRING  "My first OEM string"

EFI_STATUS
EFIAPI
MySmbiosType11DxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  // TODO 0: Declare your variables (see the table)
  EFI_STATUS            Status;
  EFI_SMBIOS_PROTOCOL   *Smbios;
  EFI_SMBIOS_HANDLE     SmbiosHandle;
  SMBIOS_TABLE_TYPE11   *Record;
  UINTN                 RecordSize;

  // TODO 1: Locate the SMBIOS protocol, check Status
  Status = gBS->LocateProtocol(
    &gEfiSmbiosProtocolGuid, NULL, (VOID**)&Smbios
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmbiosType11] Failed to locate protocol %r\n", Status));
    return Status;
  }

  // TODO 2: Work out RecordSize
  RecordSize = sizeof(SMBIOS_TABLE_TYPE11) + AsciiStrLen(MY_OEM_STRING) + 2;

  // TODO 3: Allocate a zeroed buffer, check for NULL
  Record = AllocateZeroPool(RecordSize);
  if (Record == NULL) {
    DEBUG ((DEBUG_ERROR, "[MySmbiosType11] Record is null\n"));
    return EFI_OUT_OF_RESOURCES;
  }

  // TODO 4: Fill Hdr.Type, Hdr.Length, StringCount
  Record->Hdr.Type = EFI_SMBIOS_TYPE_OEM_STRINGS;
  Record->Hdr.Length = sizeof(SMBIOS_TABLE_TYPE11);
  Record->StringCount = 1;

  // TODO 5: Copy MY_OEM_STRING to its place in the buffer
  CopyMem (Record + 1, MY_OEM_STRING, AsciiStrLen (MY_OEM_STRING));

  // TODO 6: Set SmbiosHandle, then call Add
  SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status = Smbios->Add (
    Smbios, ImageHandle, &SmbiosHandle,
    (EFI_SMBIOS_TABLE_HEADER*)Record
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySmbiosType11] Failed to add type 11: %r\n", Status));
    FreePool(Record);
    return Status;
  }

  // TODO 7: Free the buffer, print Status, return Status
  FreePool(Record);

  DEBUG ((DEBUG_INFO, "SMBIOS Type 11 Add: %r\n", Status));
  return Status;
}
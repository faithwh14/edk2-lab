#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Protocol/PciIo.h>
#include <Protocol/DriverBinding.h>
#include <IndustryStandard/Pci.h>
#include <IndustryStandard/Acpi10.h>

#define EDU_VENDOR_ID   0x1234
#define EDU_DEVICE_ID   0x11E8

// BAR index for Mem.Read / Mem.Write (0 = BAR0), not the config offset 0x10
#define EDU_BAR_INDEX             0

// Register offsets inside the BAR0 region (names are mine, values from the edu device)
#define EDU_REG_ID                0x00
#define EDU_REG_LIVENESS          0x04

#define MY_EDU_PRIVATE_SIGNATURE  SIGNATURE_32 ('M','E','D','U')

// Start() saves here what Stop() needs later
typedef struct _MY_EDU_PRIVATE_DATA {
  UINT32                 Signature;
  EFI_PCI_IO_PROTOCOL*   PciIo;
  UINT64                 OriginalAttributes;
} MY_EDU_PRIVATE_DATA;


EFI_STATUS
EFIAPI
MyEduDriverSupported(
  IN EFI_DRIVER_BINDING_PROTOCOL*   This,
  IN EFI_HANDLE                     ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL*      RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS Status;
  EFI_PCI_IO_PROTOCOL* PciIo;
  UINT16 IDs[2];

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] get pciio from openprotocol\n"));

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo,
    This->DriverBindingHandle, ControllerHandle, EFI_OPEN_PROTOCOL_BY_DRIVER
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Supported Open Protocol Failed %r\n", Status));
    return Status;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] get the vendor and device id\n"));
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 2, IDs
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] PciIO pci read has some error %r\n", Status));
    gBS->CloseProtocol (ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] Close protocol after getting the pci config info\n"));
  Status = gBS->CloseProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Unable, to, close, the, protocol"));
    return EFI_UNSUPPORTED;
  }

  if (IDs[0] != EDU_VENDOR_ID || IDs[1] != EDU_DEVICE_ID) {
    // DEBUG ((DEBUG_VERBOSE, "[MyEduDriver] The unsupported vendor id is 0x%4X and device id is 0x%4X\n", IDs[0], IDs[1]));
    return EFI_UNSUPPORTED;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] Supported Check vendor id: 0x%4X and device id: 0x%4X\n", IDs[0], IDs[1]));

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MyEduDriverStart(
  IN EFI_DRIVER_BINDING_PROTOCOL* This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL*    RemainingDevicePath OPTIONAL
  )
{
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Start\n"));

  EFI_STATUS                          Status;
  EFI_PCI_IO_PROTOCOL*                PciIo;
  UINTN                               Segment, Bus, Device, Function;
  UINT32                              Bar0Reg;  
  UINT16                              CommandReg;
  EFI_ACPI_ADDRESS_SPACE_DESCRIPTOR*  Desc;
  UINT32                              EduId;
  UINT32                              LiveRead;
  UINT32                              LiveWrite;
  UINT64                              OriginalAttributes;

  BOOLEAN                             AttributesSaved = FALSE;
  MY_EDU_PRIVATE_DATA*                Data = NULL;
  // TODO 1: declare 2 variables here: a UINTN called HandleCount,
  //         and an EFI_HANDLE pointer called HandleBuffer.

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo,
    This->DriverBindingHandle, ControllerHandle,
    EFI_OPEN_PROTOCOL_BY_DRIVER
  );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Status = PciIo->GetLocation(PciIo, &Segment, &Bus, &Device, &Function);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] GetLocation Segment: 0x%X, Bus: 0x%X, Device: 0x%X, Function: 0x%X\n", Segment, Bus, Device, Function));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [BEFORE] Command Reg value is 0x%4X\n", CommandReg));

  Status = PciIo->Attributes(PciIo, EfiPciIoAttributeOperationGet, 0, &OriginalAttributes);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }
  AttributesSaved = TRUE;

  Status = PciIo->Attributes(PciIo, EfiPciIoAttributeOperationEnable, EFI_PCI_DEVICE_ENABLE, NULL);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [AFTER] Command Reg value is 0x%4X\n", CommandReg));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint32, PCI_BASE_ADDRESSREG_OFFSET, 1, &Bar0Reg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] PCI Base address register: 0x%8X\n", Bar0Reg));

  Status = PciIo->GetBarAttributes(PciIo, 0, NULL, (VOID**)&Desc);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] BAR0 ResType=%d Gran=%ld Min=0x%lx Len=0x%lx\n", 
    Desc->ResType, Desc->AddrSpaceGranularity, Desc->AddrRangeMin, Desc->AddrLen));
  FreePool(Desc);

  // Status = PciIo->Pci.Read(Pci, EfiPciIoWidthUint32, PCI_BASE_ADDRESSREG_OFFSET, 1, );
  Status = PciIo->Mem.Read(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_ID, 1, (VOID*)&EduId);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] Edu id is 0x%08X\n", EduId));

  LiveWrite = 0x12345678;
  Status = PciIo->Mem.Write(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_LIVENESS, 1, &LiveWrite);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  Status = PciIo->Mem.Read(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_LIVENESS, 1, &LiveRead);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] LiveRead: 0x%08X, LiveWrite: 0x%08X\n", LiveRead, LiveWrite));

  if (LiveWrite != ~LiveRead) {
    Status = EFI_DEVICE_ERROR;
    goto Exit;
  }

  EFI_HANDLE* PciIoHandle;
  UINTN       NoHandle = 0;

  Status = gBS->LocateHandleBuffer(
    ByProtocol, &gEfiPciIoProtocolGuid, NULL, &NoHandle, &PciIoHandle
  );
  if (!EFI_ERROR(Status)) {
    DEBUG ((DEBUG_INFO, "[MyEduDriver] PciIo handle count: %lu\n", (UINT64)NoHandle));
    FreePool(PciIoHandle);
  }


  Data = AllocateZeroPool(sizeof(MY_EDU_PRIVATE_DATA));
  if (Data == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  Data->Signature = MY_EDU_PRIVATE_SIGNATURE;
  Data->PciIo = PciIo;
  Data->OriginalAttributes = OriginalAttributes;

  Status = gBS->InstallProtocolInterface(
    &ControllerHandle, &gEfiCallerIdGuid, EFI_NATIVE_INTERFACE, Data
  );
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  return EFI_SUCCESS;

Exit:
  if (Data != NULL) {
    FreePool(Data);
  }

  if (AttributesSaved) {
    PciIo->Attributes(PciIo, EfiPciIoAttributeOperationSet, OriginalAttributes, NULL);
  }

  gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
  return Status;
}

EFI_STATUS
EFIAPI
MyEduDriverStop(
  IN EFI_DRIVER_BINDING_PROTOCOL* This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE*                  ChildHandleBuffer OPTIONAL
  )
{
  EFI_STATUS            Status;
  MY_EDU_PRIVATE_DATA*  Data;

  DEBUG ((DEBUG_INFO, "[MyEduDriver] Stop\n"));

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiCallerIdGuid, (VOID**)&Data,
    This->DriverBindingHandle, ControllerHandle, EFI_OPEN_PROTOCOL_GET_PROTOCOL
  );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Status = gBS->UninstallProtocolInterface(ControllerHandle, &gEfiCallerIdGuid, Data);
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Data->PciIo->Attributes(Data->PciIo, EfiPciIoAttributeOperationSet, Data->OriginalAttributes, NULL);

  gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);

  FreePool(Data);

  return EFI_SUCCESS;
}

EFI_DRIVER_BINDING_PROTOCOL gEduDriverBinding = {
  MyEduDriverSupported, MyEduDriverStart, MyEduDriverStop,
  0x10,
  NULL, NULL
};


EFI_STATUS
EFIAPI
MyEduDriverDxeEntry(
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE*  SystemTable
  )
{
  DEBUG((DEBUG_INFO, "[MyEduDriverDxe] This is MyEduDriverDxeEntry Function\n"));

  return EfiLibInstallDriverBinding(
    ImageHandle, SystemTable, &gEduDriverBinding, ImageHandle
  );
}
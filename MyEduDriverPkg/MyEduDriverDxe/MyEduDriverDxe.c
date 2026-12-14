#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Protocol/PciIo.h>
#include <Protocol/DriverBinding.h>
#include <IndustryStandard/Pci.h>


// #define EDU_VENDOR_ID   0xABCD
// #define EDU_DEVICE_ID   0x1234
#define EDU_VENDOR_ID   0x1234
#define EDU_DEVICE_ID   0x11E8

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

  DEBUG ((DEBUG_INFO, "[MyEduDriver] get pciio from openprotocol\n"));

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo,
    This->DriverBindingHandle, ControllerHandle, EFI_OPEN_PROTOCOL_BY_DRIVER
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Supported Open Protocol Failed %r\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] get the vendor and device id\n"));
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 2, IDs
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] PciIO pci read has some error %r\n", Status));
    gBS->CloseProtocol (ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] Close protocol after getting the pci config info\n"));
  Status = gBS->CloseProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Unable, to, close, the, protocol"));
    return EFI_UNSUPPORTED;
  }

  if (IDs[0] != EDU_VENDOR_ID || IDs[1] != EDU_DEVICE_ID) {
    DEBUG ((DEBUG_VERBOSE, "[MyEduDriver] The unsupported device id is 0x%4X and vendor id is 0x%4X\n", IDs[0], IDs[1]));
    return EFI_UNSUPPORTED;
  }

  DEBUG ((DEBUG_ERROR, "[MyEduDriver] Supported Check vendor id: 0x%2X and device id: 0x%2X\n", IDs[0], IDs[1]));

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
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] GetLocation Segment: 0x%X, Bus: 0x%X, Device: 0x%X, Function: 0x%X\n", Segment, Bus, Device, Function));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [BEFORE] Command Reg value is 0x%4X\n", CommandReg));

  Status = PciIo->Attributes(PciIo, EfiPciIoAttributeOperationEnable, EFI_PCI_DEVICE_ENABLE, NULL);
  if (EFI_ERROR(Status)) {
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [AFTER] Command Reg value is 0x%4X\n", CommandReg));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint32, PCI_BASE_ADDRESSREG_OFFSET, 1, &Bar0Reg);
  if (EFI_ERROR(Status)) {
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] PCI Base address register: 0x%8X\n", Bar0Reg));

  Status = PciIo->GetBarAttributes(PciIo, 0, NULL, (VOID**)&Desc);
  if (EFI_ERROR(Status)) {
    gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] BAR0 ResType=%d Gran=%d Min=0x%lx Len=0x%lx\n", 
    Desc->ResType, Desc->AddrSpaceGranularity, Desc->AddrRangeMin, Desc->AddrLen));
  FreePool(Desc);

  return EFI_SUCCESS;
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
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Stop\n"));

  return  gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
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

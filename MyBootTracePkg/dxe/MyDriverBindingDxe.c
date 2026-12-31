#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiLib.h>
#include <IndustryStandard/Pci22.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/PciIo.h>
#include <Protocol/DriverBinding.h>


#define VID   0x1234
#define DID   0xabcd

EFI_STATUS
  Supported(
    IN EFI_DRIVER_BINDING_PROTOCOL  *This,
    IN EFI_HANDLE                   ControllerHandle,
    IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
    )
  {
    EFI_STATUS            Status;
    EFI_PCI_IO_PROTOCOL*  PciIo;

    UINT16                VDID[2];
    UINT16                PciStatus;

    Status = gBS->HandleProtocol(
      ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverbindingDxe] Failed to locate pciio protocol\n"));
      return EFI_NOT_FOUND;
    }

    Status = PciIo->Pci.Read(
      PciIo, EfiPciWidthUint16, PCI_VENDOR_ID_OFFSET, 2, VDID
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the vendor and device id\n"));
      return EFI_NOT_FOUND;
    }

    if (VDID[0] != VID || VDID[1] != DID) {
      DEBUG ((DEBUG_INFO, "[MyDriverBindingDxe] Not able to find the correct vendor and device id\n"));
      return EFI_NOT_FOUND;
    }

    Status = PciIo->Pci.Read(
      PciIo, EfiPciWidthUint16, PCI_PRIMARY_STATUS_OFFSET,
      1, &PciStatus
      );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read pci status config space\n"));
      return EFI_NOT_FOUND;
    }

    // Check the bit of the Status register
  if ((PciStatus >> 4 & 1u) == 0x00) {
    DEBUG ((DEBUG_INFO, "[MyDriverBindingDxe] The status bit 4 is 0, the pci capabilities are not found\n"));
    return EFI_NOT_FOUND;
  }

  return Status;
}

EFI_STATUS
Start(
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
  )
{
  EFI_STATUS            Status;
  EFI_PCI_IO_PROTOCOL*  PciIo;

  UINT8                CapPtr;
  UINT8                 CapId;

  UINTN                 Count;

  Status = gBS->HandleProtocol(
    ControllerHandle, gEfiPciIoProtocolGuid, (VOID  **)&PciIo
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverbindingDxe] Failed to locate pciio protocol\n"));
    return EFI_NOT_FOUND;
  }

  Status = PciIo->Pci.Read(
    PciIo, EfiPciWidthUint8, PCI_CAPABILITY_POINTER_OFFSET,
    1, &CapPtr
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to get the Pci capability pointer\n"));
    return EFI_NOT_FOUND;
  }

  for (Count = 0; (CapPtr > 0x40) && (Count < 48); Count++) {
    Status = PciIo->Pci.Read(
      PciIo, EfiPciWidthUint8, CapPtr, 1, &CapId
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the pci capability\n"));
      return EFI_NOT_FOUND;
    }

    if ((CapId & 0xFC) == 0x10) {
      // Handle the pcie capabilities
      DEBUG ((DEBUG_INFO, "[MyDriverBindingDxe] Pcie capabilities is found\n"));

      return EFI_SUCCESS;
    }

    Status = PciIo->Pci.Read(
      PciIo, EfiPciWidthUint8, CapPtr + 1, 1, &CapPtr
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the next capability pointer\n"));
      return EFI_NOT_FOUND;
    }
  }

  return EFI_NOT_FOUND;
}

EFI_STATUS
Stop(
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  )
{
  return EFI_SUCCESS;
}

EFI_DRIVER_BINDING_PROTOCOL   mDriverBindingProtocol = {
  Supported, Start, Stop, 0x10, NULL, NULL
};

EFI_STATUS
EFIAPI
MyDriverBindingDxeEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS Status;

  Status = EfiLibDriverBindingInstall(
    ImageHandle, SystemTable, &mDriverBindingProtocol, ImageHandle
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to install driver binding\n"));
  }

  return Status;
}

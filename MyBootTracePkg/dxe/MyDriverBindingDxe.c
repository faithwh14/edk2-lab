#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiLib.h>
#include <IndustryStandard/Pci22.h>
#include <IndustryStandard/PciExpress21.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/PciIo.h>
#include <Protocol/DriverBinding.h>
#include <Library/MemoryAllocationLib.h>

#include "MyLinkHealth.h"


#define VID   0x1234
#define DID   0xabcd

EFI_STATUS
EFIAPI
MyLinkHealthGetCap(
  IN MY_LINK_HEALTH_PROTOCOL  *This,
  OUT UINT16                  *Width,
  OUT UINT16                  *Speed
  )
{
  MY_LINK_HEALTH_PRIVATE_DATA *Private;

  if (This == NULL || Width == NULL || Speed == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = LINK_HEALTH_CR(This);

  *Width = Private->CapWidth;
  *Speed = Private->CapSpeed;

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MyLinkHealthGetSta(
  IN MY_LINK_HEALTH_PROTOCOL  *This,
  OUT UINT16                  *Width,
  OUT UINT16                  *Speed
  )
{
  EFI_STATUS                  Status;
  MY_LINK_HEALTH_PRIVATE_DATA *Private;
  PCI_REG_PCIE_LINK_STATUS    LnkSta;

  if (This == NULL || Width == NULL || Speed == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Private = LINK_HEALTH_CR(This);

  Status = Private->PciIo->Pci.Read(
    Private->PciIo, EfiPciIoWidthUint16,
    Private->CapPtr + 0x12, 1, &LnkSta.Uint16
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the pci register link status\n"));
    return Status;
  }

  *Speed = LnkSta.Bits.CurrentLinkSpeed;
  *Width = LnkSta.Bits.NegotiatedLinkWidth;

  return EFI_SUCCESS;
}

// Private Function
EFI_STATUS
InstallLinkHealth(
  IN EFI_HANDLE           ControllerHandle,
  IN EFI_PCI_IO_PROTOCOL  *PciIo,
  IN UINT8                CapPtr
  )
{
  EFI_STATUS                    Status;
  // MY_LINK_HEALTH_PROTOCOL MyLinkHealthProtocol;
  MY_LINK_HEALTH_PRIVATE_DATA   *Private;
  PCI_REG_PCIE_LINK_CAPABILITY  LnkCap;

  Private = AllocateZeroPool(sizeof(*Private));
  if (Private == NULL) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to allocate memory to the link health private data\n"));
    return EFI_NOT_FOUND;
  }

  // Read the lnkcap width and speed
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint32, CapPtr + 0x0C, 1, &LnkCap.Uint32
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the link status\n"));
    FreePool(Private);
    return Status;
  }

  Private->Signature  = MY_LINK_SIGNATURE;
  Private->PciIo      = PciIo;
  Private->CapPtr     = CapPtr;
  Private->CapSpeed = (UINT16)(LnkCap.Bits.MaxLinkSpeed);
  Private->CapWidth = (UINT16)(LnkCap.Bits.MaxLinkWidth);

  Private->Proto.GetCap = MyLinkHealthGetCap;
  Private->Proto.GetSta = MyLinkHealthGetSta;

  Status = gBS->InstallMultipleProtocolInterfaces(
    &ControllerHandle, &gEfiMyLinkHealthProtocolGuid,
    &Private->Proto, NULL
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBidningDxe] Failed to install multiple protocol\n"));
    FreePool(Private);
    return Status;
  }

  return Status;
}

// Implementation

EFI_STATUS
EFIAPI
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
      PciIo, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 2, VDID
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
      PciIo, EfiPciIoWidthUint16, PCI_PRIMARY_STATUS_OFFSET,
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
EFIAPI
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
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID  **)&PciIo
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverbindingDxe] Failed to locate pciio protocol\n"));
    return EFI_NOT_FOUND;
  }

  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint8, PCI_CAPBILITY_POINTER_OFFSET,
    1, &CapPtr
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to get the Pci capability pointer\n"));
    return EFI_NOT_FOUND;
  }

  for (Count = 0; (CapPtr >= 0x40) && (Count < 48); Count++) {
    Status = PciIo->Pci.Read(
      PciIo, EfiPciIoWidthUint8, CapPtr, 1, &CapId
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the pci capability\n"));
      return EFI_NOT_FOUND;
    }

    // if ((CapId & 0xFC) == 0x10) {
    if (CapId == 0x10) {
      // Handle the pcie capabilities
      DEBUG ((DEBUG_INFO, "[MyDriverBindingDxe] Pcie capabilities is found\n"));

      Status = InstallLinkHealth(ControllerHandle, PciIo, CapPtr);
      if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to install link health\n"));
        return Status;
      }

      return EFI_SUCCESS;
    }

    Status = PciIo->Pci.Read(
      PciIo, EfiPciIoWidthUint8, CapPtr + 1, 1, &CapPtr
      );
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to read the next capability pointer\n"));
      return EFI_NOT_FOUND;
    }
  }

  return EFI_NOT_FOUND;
}

EFI_STATUS
EFIAPI
Stop(
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE                   *ChildHandleBuffer OPTIONAL
  )
{
  EFI_STATUS                  Status;
  MY_LINK_HEALTH_PRIVATE_DATA *Private;
  MY_LINK_HEALTH_PROTOCOL     *LinkHealth;

  Status = gBS->HandleProtocol(
    ControllerHandle, &gEfiMyLinkHealthProtocolGuid,
    (VOID**)&LinkHealth
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to get link health protocol from the controller handle\n"));
    return EFI_NOT_FOUND;
  }

  Status = gBS->UninstallMultipleProtocolInterfaces(
    ControllerHandle, &gEfiMyLinkHealthProtocolGuid,
    LinkHealth, NULL
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyDriverBindingDxe] Failed to uninstall multiple protocols\n"));
    return Status;
  }

  Private = LINK_HEALTH_CR(LinkHealth);
  FreePool(Private);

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
